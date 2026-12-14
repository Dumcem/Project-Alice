#include "campaign_end.hpp"
#include "gui_event.hpp"
#include "game_scene.hpp"

TEST_CASE_METHOD(battle_action_fixture, "National recaps use the live session and require explicit confirmation", "[campaign_end]") {
	using mode = sys::network_mode_type;
	auto& world = state->world;
	state->local_player_nation = texas;
	state->current_scene = game_scene::basic_game();
	state->start_date = sys::absolute_time_point({1800, 1, 1});
	state->end_date = sys::absolute_time_point({9999, 1, 1});
	state->defines.alice_event_taken_auto_days = 30;
	world.nation_set_is_player_controlled(ally, false);
	world.nation_set_owned_province_count(texas, 1);
	parse("", R"(
		country_event = {
			id = 101 fire_only_once = yes
			trigger = {
				ai = no year = 1901 NOT = { year = 1902 }
				OR = {
					AND = { has_global_flag = project_alice has_global_flag = alice_single_player }
					AND = { NOT = { has_global_flag = project_alice } NOT = { has_global_flag = multiplayer } }
				}
				NOT = { has_global_flag = acknowledged }
				NOT = { has_country_flag = pending }
				NOT = { any_country = { has_country_flag = pending } }
			}
			immediate = { set_global_flag = acknowledged set_country_flag = pending }
			option = { name = continue_playing clr_country_flag = pending }
			option = { name = alice_offer_end_game clr_country_flag = pending }
		}
	)");
	auto& defs = state->national_definitions;
	defs.global_flag_variables.resize((defs.num_allocated_global_flags + 7) / 8);
	auto ack = context.map_of_global_flags.at("acknowledged");
	auto check_year = [&](int year) {
		state->current_date = sys::date({year, 1, 1}, state->start_date);
		while((state->current_date.value & 31) != 31)
			state->current_date += 1;
		event::update_events(*state);
	};
	check_year(1900);
	REQUIRE(state->pending_f_n_event.empty());
	for(auto session : {mode::host, mode::client}) {
		state->network_mode = session;
		check_year(1901);
		CHECK(state->pending_f_n_event.empty());
		CHECK_FALSE(defs.is_global_flag_variable_set(ack));
	}
	state->network_mode = mode::single_player;
	{ // Manual acknowledgement or a pending window suppresses automatic dispatch.
		world.nation_set_flag_variables(texas, context.map_of_national_flags.at("pending"), true);
		check_year(1901);
		CHECK(state->pending_f_n_event.empty());
		world.nation_set_flag_variables(texas, context.map_of_national_flags.at("pending"), false);
		defs.set_global_flag_variable(ack, true);
		check_year(1901);
		CHECK(state->pending_f_n_event.empty());
		defs.set_global_flag_variable(ack, false);
	}
	check_year(1901);
	REQUIRE(state->pending_f_n_event.size() == 1u);
	auto pending = state->pending_f_n_event.front();
	REQUIRE(event::offers_campaign_end(*state, pending.e));
	CHECK(defs.is_global_flag_variable_set(ack));
	CHECK(flag(texas, "pending"));
	ui::campaign_end_prompt prompt;
	CHECK_FALSE(prompt.select(*state, pending, true));
	CHECK_FALSE(prompt.select(*state, pending, false));
	REQUIRE(prompt.confirming);

	SECTION("Cancel, continue and switch country") {
		CHECK_FALSE(prompt.select(*state, pending, false));
		CHECK_FALSE(prompt.confirming);
		event::take_option(*state, pending, 0);
		CHECK_FALSE(flag(texas, "pending"));
		world.nation_set_is_player_controlled(texas, false);
		world.nation_set_is_player_controlled(mexico, true);
		world.nation_set_owned_province_count(mexico, 1);
		state->local_player_nation = mexico;
		check_year(1901);
		CHECK(state->pending_f_n_event.empty());
		CHECK_FALSE(state->current_scene.final_scene);
	}
	SECTION("Timeout while confirming is always safe") {
		state->current_date += 30;
		CHECK_FALSE(prompt.select(*state, pending, true));
		event::update_events(*state);
		CHECK(state->pending_f_n_event.empty());
		CHECK_FALSE(flag(texas, "pending"));
		CHECK_FALSE(state->current_scene.final_scene);
	}
	SECTION("Restore the same event under different network modes") {
		std::vector<uint8_t> save(sys::sizeof_save_section(*state));
		auto end = sys::write_save_section(save.data(), *state);
		state->pending_f_n_event.clear();
		REQUIRE(sys::read_save_section(save.data(), end, *state) == end);
		REQUIRE(state->pending_f_n_event.size() == 1u);
		for(auto session : {mode::host, mode::client}) {
			state->network_mode = session;
			CHECK_FALSE(event::show_free_national_event(*state, pending.e));
			CHECK_FALSE(prompt.select(*state, pending, true));
			CHECK_FALSE(state->current_scene.final_scene);
			CHECK_FALSE(event::test_global_flag(*state, context.map_of_global_flags.at("alice_single_player")));
		}
		state->network_mode = mode::single_player;
		CHECK(event::show_free_national_event(*state, pending.e));
		CHECK(event::test_global_flag(*state, context.map_of_global_flags.at("alice_single_player")));
	}
	SECTION("Pending commands and a changed recipient prevent stale confirmation") {
		state->local_player_nation = mexico;
		CHECK_FALSE(prompt.select(*state, pending, true));
		state->local_player_nation = texas;
		command::command_data queued{command::command_type::advance_tick, state->local_player_id};
		state->singleplayer_commands.push(queued);
		CHECK_FALSE(prompt.select(*state, pending, true));
		CHECK_FALSE(state->current_scene.final_scene);
		state->singleplayer_commands.pop();
		REQUIRE(prompt.select(*state, pending, true));
	}
	SECTION("The final scene preserves the last played day and scores") {
		world.nation_set_rank(texas, 4);
		world.nation_set_prestige(texas, 113.f);
		world.nation_set_industrial_score(texas, 79);
		world.nation_set_military_score(texas, 27);
		auto snapshot = [&] {
			auto n = state->local_player_nation;
			auto prestige = nations::prestige_score(*state, n);
			auto industry = world.nation_get_industrial_score(n);
			auto military = world.nation_get_military_score(n);
			return std::make_tuple(state->current_date, n, world.nation_get_rank(n), prestige,
					industry, military, int32_t(prestige + industry + military));
		};
		auto before = snapshot();
		state->actual_game_speed.store(5);
		REQUIRE(prompt.select(*state, pending, true));
		CHECK(state->current_scene.id == game_scene::scene_id::end_screen);
		CHECK(state->current_scene.enforced_pause);
		CHECK(state->actual_game_speed.load() == 0);
		CHECK(state->pending_f_n_event.empty());
		CHECK_FALSE(flag(texas, "pending"));
		state->single_game_tick();
		CHECK(snapshot() == before);
		CHECK_FALSE(prompt.select(*state, pending, true));
	}
	SECTION("Manual event at capacity and scripted fallback") {
		event::take_option(*state, pending, 1);
		CHECK_FALSE(state->current_scene.final_scene);
		auto manual = world.create_national_event();
		world.national_event_get_options(manual) = world.free_national_event_get_options(pending.e);
		state->current_date = sys::last_calendar_date;
		event::trigger_national_event(*state, manual, texas, 1, 2);
		REQUIRE(state->pending_n_event.size() == 1u);
		auto recalled = state->pending_n_event.front();
		ui::campaign_end_prompt manual_prompt;
		CHECK_FALSE(manual_prompt.select(*state, recalled, false));
		REQUIRE(manual_prompt.select(*state, recalled, true));
		CHECK(state->current_date == sys::last_calendar_date);
		CHECK(state->current_scene.final_scene);
	}
}
