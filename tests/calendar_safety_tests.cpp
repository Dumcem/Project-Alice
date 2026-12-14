#include "calendar_safety.hpp"
#include "effect_parsing.hpp"
#include "headless_run.hpp"

namespace sys {
void purge_expired_province_modifiers(state&);
void purge_expired_national_province_modifiers(state&);
}

TEST_CASE("Calendar advancement preserves the configured end and the last usable day", "[calendar]") {
	for(auto const start_year : {1836, 1900, 2000}) {
		const auto start = sys::absolute_time_point(sys::year_month_day{start_year, 1, 1});
		const auto distant = sys::absolute_time_point(sys::year_month_day{9999, 1, 1});
		auto current = sys::date{65533};
		CHECK(sys::advance_calendar_day(current, start, distant) == sys::calendar_step::playable);
		CHECK(current == sys::last_calendar_date);
		CHECK(sys::calendar_capacity_stop(current, start, distant));
		for(int i = 0; i < 2; ++i) {
			CHECK(sys::advance_calendar_day(current, start, distant) == sys::calendar_step::capacity_stop);
			CHECK(current == sys::last_calendar_date);
		}
		CHECK_FALSE(sys::try_shift_calendar_date(current, 2));
		CHECK(current == sys::last_calendar_date);
		CHECK(sys::try_shift_calendar_date(current, -1));
		CHECK(current == sys::date{65533});

		const auto physical_end = start + 65534;
		CHECK(sys::advance_calendar_day(current, start, physical_end) == sys::calendar_step::configured_end);
		CHECK(current == sys::last_calendar_date);
		CHECK_FALSE(sys::calendar_capacity_stop(current, start, physical_end));

		current = sys::date{0};
		const auto ordinary = start + 2;
		CHECK(sys::advance_calendar_day(current, start, ordinary) == sys::calendar_step::playable);
		CHECK(sys::advance_calendar_day(current, start, ordinary) == sys::calendar_step::configured_end);
		CHECK(current == sys::date{2});
		CHECK(sys::advance_calendar_day(current, start, ordinary) == sys::calendar_step::configured_end);
		CHECK(current == sys::date{2});
	}
	const sys::absolute_time_point tgc_start(sys::year_month_day{1836, 1, 1});
	CHECK(sys::last_calendar_date.to_ymd(tgc_start) == (sys::year_month_day{2015, 6, 5}));
}

TEST_CASE("Finite modifier dates stay valid and use the existing merge and expiry rules", "[calendar]") {
	const auto before_limit = sys::date{65532};
	CHECK(sys::modifier_expiration(sys::date{9}, 20) == sys::date{29});
	CHECK(sys::modifier_expiration(before_limit, 1) == sys::date{65533});
	for(auto days : {2, 3, 4, 14600, 23725, 32767, INT32_MAX})
		CHECK(sys::modifier_expiration(before_limit, days) == sys::last_calendar_date);
	const auto start = sys::absolute_time_point(sys::year_month_day{1836, 1, 1});
	CHECK(sys::modifier_expiration(sys::date(sys::year_month_day{1975, 6, 16}, start), 14600) == sys::last_calendar_date);
	CHECK(sys::modifier_expiration(sys::date(sys::year_month_day{1950, 6, 22}, start), 23725) == sys::last_calendar_date);

	auto state = std::make_unique<sys::state>();
	auto n = state->world.create_nation();
	auto p = state->world.create_province();
	auto id = state->world.create_modifier();
	auto nation = state->world.nation_get_current_modifiers(n);
	auto province = state->world.province_get_current_modifiers(p);
	auto add = [&](sys::date d) {
		sys::add_modifier_to_nation(*state, n, id, d);
		sys::add_modifier_to_province(*state, p, id, d);
		REQUIRE(nation.size() == 1);
		REQUIRE(province.size() == 1);
	};
	auto purge = [&] {
		sys::purge_expired_national_province_modifiers(*state);
		sys::purge_expired_province_modifiers(*state);
	};
	add(sys::date{50});
	add(sys::date{40});
	CHECK(nation[0].expiration == sys::date{50});
	CHECK(province[0].expiration == sys::date{50});
	add(sys::date{51});
	state->current_date = sys::date{51};
	purge();
	REQUIRE(nation.size() == 1);
	REQUIRE(province.size() == 1);
	state->current_date = sys::date{52};
	purge();
	CHECK(nation.size() == 0);
	CHECK(province.size() == 0);

	add(sys::modifier_expiration(before_limit, 23725));
	state->current_date = sys::last_calendar_date;
	purge();
	REQUIRE(nation.size() == 1);
	REQUIRE(province.size() == 1);
	CHECK(nation[0].expiration == sys::last_calendar_date);
	CHECK(province[0].expiration == sys::last_calendar_date);
	add(sys::date{});
	add(sys::last_calendar_date);
	purge();
	CHECK_FALSE(bool(nation[0].expiration));
	CHECK_FALSE(bool(province[0].expiration));
}

TEST_CASE("Script modifier durations are checked before narrowing and use finite expiry", "[calendar]") {
	auto state = std::make_unique<sys::state>();
	const auto n = state->world.create_nation();
	const auto p = state->world.create_province();
	const auto modifier = state->world.create_modifier();
	state->world.province_set_nation_from_province_ownership(p, n);
	state->current_date = sys::date{65533};
	parsers::scenario_building_context context{*state};
	context.map_of_modifiers.emplace("boundary_modifier", modifier);

	using slot = trigger::slot_contents;
	auto compile = [&](std::string_view source, slot scope, parsers::error_handler& errors) {
		parsers::effect_building_context effect_context{context, scope, slot::empty, slot::empty};
		parsers::token_generator generator{source.data(), source.data() + source.size()};
		return parsers::make_effect(generator, errors, effect_context);
	};
	parsers::error_handler errors("calendar fixture");
	compile("add_country_modifier = { name = boundary_modifier duration = 32768 }", slot::nation, errors);
	CHECK(errors.accumulated_errors.find("exceeds 32767") != std::string::npos);
	compile("add_province_modifier = { name = boundary_modifier duration = 32768 }", slot::province, errors);
	CHECK(std::count(errors.accumulated_errors.begin(), errors.accumulated_errors.end(), '\n') == 2);

	parsers::error_handler valid("calendar fixture");
	auto timed = compile("add_country_modifier = { name = boundary_modifier duration = 32767 }", slot::province, valid);
	auto timed_province = compile("add_province_modifier = { name = boundary_modifier duration = 23725 }", slot::province, valid);
	REQUIRE(valid.accumulated_errors.empty());
	effect::execute(*state, timed, trigger::to_generic(p), -1, -1, 1, 2);
	effect::execute(*state, timed_province, trigger::to_generic(p), -1, -1, 1, 2);
	auto nation = state->world.nation_get_current_modifiers(n);
	auto province = state->world.province_get_current_modifiers(p);
	REQUIRE(nation.size() == 1);
	REQUIRE(province.size() == 1);
	CHECK(nation[0].expiration == sys::last_calendar_date);
	CHECK(province[0].expiration == sys::last_calendar_date);
}

TEST_CASE("A loaded calendar stop survives repeated ticks and queued multiplayer advances", "[calendar]") {
	auto state = std::make_unique<sys::state>();
	state->start_date = sys::absolute_time_point(sys::year_month_day{1900, 1, 1});
	state->end_date = sys::absolute_time_point(sys::year_month_day{9999, 1, 1});
	state->current_date = sys::last_calendar_date;
	auto n = state->world.create_nation();
	auto p = state->world.create_province();
	auto m = state->world.create_modifier();
	const auto player = state->world.create_mp_player();
	state->world.force_create_player_nation(n, player);
	sys::add_modifier_to_nation(*state, n, m, sys::last_calendar_date);
	sys::add_modifier_to_province(*state, p, m, sys::date{});
	auto const save_size = sys::sizeof_save_section(*state);
	auto buf = std::make_unique<uint8_t[]>(save_size);
	REQUIRE(sys::write_save_section(buf.get(), *state) == buf.get() + save_size);
	const auto mode_before = state->network_mode;
	for(auto mode : {sys::network_mode_type::single_player, sys::network_mode_type::host, sys::network_mode_type::client}) {
		// Restore under the same reader mode as the writer, then exercise the
		// already queued command in each session mode.
		state->network_mode = mode_before;
		state->current_date = sys::date{0};
		state->world.nation_get_current_modifiers(n).clear();
		state->world.province_get_current_modifiers(p).clear();
		sys::read_save_section(buf.get(), buf.get() + save_size, *state);
		state->network_mode = mode;
		REQUIRE(state->current_date == sys::last_calendar_date);
		auto nm = state->world.nation_get_current_modifiers(n);
		auto pm = state->world.province_get_current_modifiers(p);
		REQUIRE(nm.size() == 1);
		REQUIRE(pm.size() == 1);
		CHECK(nm[0].expiration == sys::last_calendar_date);
		CHECK_FALSE(bool(pm[0].expiration));
		const auto checksum = state->get_mp_state_checksum();
		command::command_data queued{command::command_type::advance_tick, player};
		command::advance_tick_data payload{{}, 5, sys::last_calendar_date};
		queued << payload;
		for(int i = 0; i < 2; ++i) {
			const auto tick_before = state->tick_start_counter.load();
			state->single_game_tick();
			CHECK(state->tick_start_counter.load() == tick_before);
			command::execute_command(*state, queued);
			CHECK(state->current_date == sys::last_calendar_date);
		}
		if(mode == sys::network_mode_type::single_player) {
			headless::run(*state, 1, "");
			CHECK(state->current_date == sys::last_calendar_date);
		}
		CHECK(state->get_mp_state_checksum().is_equal(checksum));
	}
}
