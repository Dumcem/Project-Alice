#include <chrono>
#include <cstdio>
#include <filesystem>
#include "ai_economy.hpp"
#include "advanced_province_buildings.hpp"
#include "commands.hpp"
#include "culture.hpp"
#include "fif_common.hpp"
#include "effect_parsing.hpp"
#include "trigger_parsing.hpp"
#include "construction.hpp"
#include "nations.hpp"
#include "province.hpp"
#include "gui_map_legend.hpp"

namespace building_tests {
struct sites : fixture {
	dcon::state_definition_id region = state->world.create_state_definition();

	void enable() {
		state->current_scene.game_in_progress = true;
		for(auto n : { owner, other }) {
			state->world.nation_set_combined_issue_rules(n, issue_rule::build_university | issue_rule::build_bank | issue_rule::build_railway);
			state->world.nation_set_max_building_level(n, uint8_t(type::university), 8);
		}
	}

	void add_state(dcon::state_definition_id base, dcon::nation_id n, size_t start, size_t count) {
		auto& w = state->world;
		auto si = w.create_state_instance();
		w.state_instance_set_definition(si, base);
		w.force_create_state_ownership(si, n);
		w.state_instance_set_capital(si, land[start]);
		w.force_create_local_market(w.create_market(), si);
		for(size_t i = start; i < start + count; ++i) {
			auto p = land[i];
			w.force_create_abstract_state_membership(p, base);
			w.province_set_state_membership(p, si);
			w.province_set_nation_from_province_ownership(p, n);
			w.province_set_nation_from_province_control(p, n);
			w.province_set_is_coast(p, true);
		}
	}

	sites(size_t count = 3) {
		parse("college = { type = university one_per_state = yes }");
		add_state(region, owner, 0, count);
		enable();
	}

	bool can(size_t index, type t = type::university) {
		return command::can_begin_province_building_construction(*state, owner, land[index], t);
	}
};

TEST_CASE("New sites respect state instances while inherited sites can upgrade", "[building_state]") {
	sites f;
	auto& w = f.state->world;
	f.add_state(f.region, f.other, 3, 2);
	f.add_state(w.create_state_definition(), f.owner, 5, 1);
	REQUIRE(f.def(type::university).one_per_state);
	CHECK(f.can(0));
	f.level(f.land[0], type::university, 1);
	CHECK(f.can(0));
	CHECK_FALSE(f.can(1));
	CHECK(f.can(5));
	CHECK_FALSE(f.can(3));
	CHECK(command::can_begin_province_building_construction(*f.state, f.other, f.land[3], type::university));
	f.level(f.land[1], type::university, 2);
	CHECK(f.can(0));
	CHECK(f.can(1));
	CHECK_FALSE(f.can(2));
	f.level(f.land[0], type::university, 8);
	CHECK_FALSE(f.can(0));
	w.province_set_modifier_values(f.land[1], sys::provincial_mod_offsets::min_build_university, 6.f);
	CHECK_FALSE(f.can(1));
	w.province_set_modifier_values(f.land[1], sys::provincial_mod_offsets::min_build_university, 0.f);
	w.province_set_nation_from_province_control(f.land[1], f.other);
	CHECK_FALSE(f.can(1));
	w.province_set_nation_from_province_control(f.land[1], f.owner);
	w.province_set_siege_progress(f.land[1], 0.1f);
	CHECK_FALSE(f.can(1));
	w.province_set_siege_progress(f.land[1], 0.f);
	CHECK(f.can(1));
	w.nation_set_combined_issue_rules(f.owner, 0);
	CHECK_FALSE(f.can(1));
}

TEST_CASE("Simultaneous building orders reserve one site across save and scenario reload", "[building_state]") {
	sites f;
	auto& s = *f.state;
	s.local_player_id = s.world.create_mp_player();
	s.world.force_create_player_nation(f.owner, s.local_player_id);
	for(size_t i : {0, 1}) {
		REQUIRE(f.can(i));
		command::begin_province_building_construction(s, f.owner, f.land[i], type::university);
	}
	for(bool expected : {true, false}) {
		auto* order = s.singleplayer_commands.front();
		REQUIRE(order);
		CHECK(command::try_execute_command(s, *order) == expected);
		s.singleplayer_commands.pop();
	}
	CHECK_FALSE(f.can(0));
	CHECK_FALSE(f.can(1));
	f.reload();
	nations::restore_state_instances(*f.state);
	f.enable();
	CHECK(f.def(type::university).one_per_state);
	CHECK(province::has_province_building_being_built(*f.state, f.land[0], type::university));
	CHECK_FALSE(province::has_province_building_being_built(*f.state, f.land[1], type::university));
	CHECK_FALSE(f.can(1));
	// The fixture has no goods cost. Advance the clock of the restored order.
	for(auto order : f.state->world.province_get_province_building_construction(f.land[0]))
		order.set_construction_days(10000);
	economy::resolve_constructions(*f.state);
	CHECK(f.state->world.province_get_building_level(f.land[0], uint8_t(type::university)) == 1);
	CHECK(f.can(0));
	CHECK_FALSE(f.can(1));
}

TEST_CASE("State limits are opt-in per building and cover specialized construction paths", "[building_state]") {
	sites f;
	f.parse("bank = { type = bank one_per_state = no } rail = { type = infrastructure } "
		"fort = { type = fort one_per_state = yes } port = { type = naval_base one_per_state = yes }");
	for(auto t : {type::bank, type::railroad, type::fort, type::naval_base}) {
		CAPTURE(int(t));
		f.state->world.nation_set_max_building_level(f.owner, uint8_t(t), 3);
		CHECK(f.can(1, t));
		f.level(f.land[0], t, 1);
		CHECK(f.can(0, t));
		CHECK(f.can(1, t) == (t == type::bank || t == type::railroad));
		f.def(t).one_per_state = true;
		CHECK_FALSE(f.can(1, t));
	}
	CHECK(f.can(1));
	CHECK_FALSE(province::generic_can_build_railroads(*f.state, f.land[1], f.owner));
	f.def(type::naval_base).one_per_state = false;
	f.state->world.state_instance_set_naval_base_is_taken(f.state->world.province_get_state_membership(f.land[0]), true);
	CHECK_FALSE(f.can(1, type::naval_base));
	CHECK(f.can(0, type::naval_base));
}

TEST_CASE("Acquisition keeps existing sites and blocks further new construction", "[building_state]") {
	sites f;
	auto& w = f.state->world;
	f.add_state(f.region, f.other, 3, 2);
	f.parse("port = { type = naval_base one_per_state = yes }");
	w.nation_set_owned_province_count(f.owner, 32);
	w.nation_set_owned_province_count(f.other, 2);
	w.state_instance_set_naval_base_is_taken(w.province_get_state_membership(f.land[0]), true);
	for(auto t : { type::university, type::naval_base }) {
		w.nation_set_max_building_level(f.owner, uint8_t(t), 4);
		f.level(f.land[0], t, 1);
		f.level(f.land[4], t, 2);
	}
	f.parse("rail = { type = infrastructure max_level = 8 }");
	f.level(f.land[4], type::railroad, 12);
	w.nation_set_max_building_level(f.owner, uint8_t(type::railroad), 6);
	province::change_province_owner(*f.state, f.land[4], f.owner);
	CHECK(w.province_get_building_level(f.land[4], uint8_t(type::railroad)) == 12);
	CHECK_FALSE(f.can(4, type::railroad));
	for(auto t : { type::university, type::naval_base }) {
		CHECK(w.province_get_building_level(f.land[4], uint8_t(t)) == 2);
		CHECK(f.can(4, t));
		CHECK_FALSE(f.can(1, t));
	}
}

TEST_CASE("AI rechecks building reservations within a single batch", "[building_state]") {
	for(bool limited : { true, false }) {
		sites f(34);
		auto& w = f.state->world;
		f.def(type::university).one_per_state = limited;
		w.nation_set_owned_province_count(f.owner, 34);
		w.nation_set_is_civilized(f.owner, true);
		w.nation_set_treasury(f.owner, 10000.f);
		w.nation_set_construction_spending(f.owner, 100);
		w.nation_set_capital(f.owner, f.land[0]);
		ai::update_ai_econ_construction(*f.state);
		int queued = 0;
		for(auto p : f.land)
			queued += province::has_province_building_being_built(*f.state, p, type::university);
		CHECK(queued == (limited ? 1 : 34));
	}
}

TEST_CASE("Compressed building scenario loads in isolation and hashes the state rule", "[building_state]") {
	sites f;
	f.parse("college = { type = university one_per_state = yes research_points_modifier = 0.001 }");
	f.level(f.land[0], type::university, 7);
	f.level(f.land[1], type::university, 8);
	auto suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
	auto path = std::filesystem::current_path() / ("alice-building-" + suffix + ".bin");
	auto base = std::filesystem::path(simple_fs::get_full_name(simple_fs::get_or_create_scenario_directory()));
	auto name = path.lexically_relative(base).make_preferred().native();
	REQUIRE_FALSE(name.empty());
	REQUIRE_FALSE(std::filesystem::exists(path));
	struct cleanup {
		std::filesystem::path file;
		~cleanup() {
			std::error_code error;
			std::filesystem::remove(file, error);
		}
	} guard{path};

	sys::write_scenario_file(*f.state, name, 1);
	auto digest = f.state->scenario_checksum;
	auto restored = std::make_unique<sys::state>();
	// Skip local gamerule preferences and single-player JIT. No connection is opened.
	restored->network_mode = sys::network_mode_type::client;
	REQUIRE(sys::try_read_scenario_and_save_file(*restored, name, 42u));
	CHECK(restored->scenario_checksum.is_equal(digest));
	f.def(type::university).one_per_state = false;
	sys::write_scenario_file(*f.state, name, 2);
	CHECK_FALSE(f.state->scenario_checksum.is_equal(digest));
	f.state = std::move(restored);
	f.resize();
	CHECK(f.def(type::university).one_per_state);
	CHECK(f.state->world.province_get_building_level(f.land[0], uint8_t(type::university)) == 7);
	CHECK(f.state->world.province_get_building_level(f.land[1], uint8_t(type::university)) == 8);
	f.check(0.015f);
}


TEST_CASE("Active railway sources rebuild above the local cap across reload", "[building_state]") {
	sites f;
	f.parse("rail = { type = infrastructure max_level = 8 }");
	constexpr auto rail = uint8_t(type::railroad);
	{
		auto& w = f.state->world;
		w.technology_resize_increase_building(economy::max_building_types);
		w.invention_resize_increase_building(economy::max_building_types);
		w.nation_resize_active_technologies(249);
		w.nation_resize_active_inventions(6);
		for(int i = 0; i < 249; ++i) {
			auto tech = w.create_technology();
			w.technology_set_increase_building(tech, type::railroad, true);
			w.nation_set_active_technologies(f.owner, tech, i < 3);
			w.nation_set_active_technologies(f.other, tech, true);
		}
		for(int i = 0; i < 6; ++i) {
			auto inv = w.create_invention();
			w.invention_set_increase_building(inv, type::railroad, true);
			w.nation_set_active_inventions(f.owner, inv, true);
			w.nation_set_active_inventions(f.other, inv, true);
		}
		f.level(f.land[0], type::railroad, 7);
	}
	auto check = [&]() {
		auto& s = *f.state;
		culture::clear_existing_tech_effects(s);
		culture::repopulate_technology_effects(s);
		culture::repopulate_invention_effects(s);
		CHECK(s.world.nation_get_max_building_level(f.owner, rail) == 9);
		CHECK(s.world.nation_get_max_building_level(f.other, rail) == 255);
		s.world.province_set_modifier_values(f.land[0], sys::provincial_mod_offsets::min_build_railroad, 1.f);
		CHECK(province::generic_can_build_railroads(s, f.land[0], f.owner));
	};
	check();
	f.reload();
	check();
}

TEST_CASE("Physical limits preserve technology, local difficulty and inherited levels", "[building_state]") {
	for(int maximum : {8, 10, 12, 16, 127, 128, 254, 255, 256}) {
		CAPTURE(maximum);
		sites f;
		auto& w = f.state->world;
		auto p = f.land[0];
		constexpr auto rail = uint8_t(type::railroad);
		f.parse("rail = { type = infrastructure max_level = " + std::to_string(maximum) + " }");
		REQUIRE(f.def(type::railroad).max_level == maximum);
		w.province_resize_advanced_province_building_max_private_size(advanced_province_buildings::list::total);
		int cap = std::min(maximum, 255);
		f.level(p, type::railroad, uint8_t(cap - 1));
		w.nation_set_max_building_level(f.owner, rail, uint8_t(cap - 1));
		CHECK_FALSE(f.can(0, type::railroad));
		w.nation_set_max_building_level(f.owner, rail, uint8_t(cap));
		CHECK(f.can(0, type::railroad));
		w.province_set_modifier_values(p, sys::provincial_mod_offsets::min_build_railroad, 1.f);
		CHECK_FALSE(f.can(0, type::railroad));
		if(cap < 255) {
			w.nation_set_max_building_level(f.owner, rail, uint8_t(cap + 1));
			CHECK(f.can(0, type::railroad));
		}
		auto project = w.force_create_province_building_construction(p, f.owner);
		w.province_building_construction_set_type(project, rail);
		w.province_building_construction_set_construction_days(project, 10000);
		w.province_building_construction_get_purchased_goods(project)[0] = 3.f;
		w.province_set_modifier_values(p, sys::provincial_mod_offsets::min_build_railroad, 4.f);
		w.nation_set_max_building_level(f.owner, rail, 1);
		economy::resolve_constructions(*f.state);
		CHECK(province::has_railroads_being_built(*f.state, p));
		w.nation_set_max_building_level(f.owner, rail, uint8_t(cap));
		f.def(type::railroad).max_level = cap - 1;
		economy::resolve_constructions(*f.state);
		REQUIRE(province::has_railroads_being_built(*f.state, p));
		CHECK(w.province_building_construction_get_purchased_goods(project)[0] == 3.f);
		f.def(type::railroad).max_level = maximum;
		economy::resolve_constructions(*f.state);
		CHECK_FALSE(province::has_railroads_being_built(*f.state, p));
		CHECK(w.province_get_building_level(p, rail) == cap);
		w.nation_set_max_building_level(f.owner, rail, 255);
		w.province_set_modifier_values(p, sys::provincial_mod_offsets::min_build_railroad, -1.f);
		CHECK_FALSE(f.can(0, type::railroad));
		CHECK_FALSE(province::generic_can_build_railroads(*f.state, p, f.owner));
		f.reload();
		CHECK(f.def(type::railroad).max_level == maximum);
		CHECK(f.state->world.province_get_building_level(p, rail) == cap);
	}
}

TEST_CASE("Rail orders recheck the physical cap and the queue at execution", "[building_state]") {
	sites f;
	f.parse("rail = { type = infrastructure max_level = 10 }");
	auto& s = *f.state;
	auto p = f.land[0];
	s.local_player_id = s.world.create_mp_player();
	s.world.force_create_player_nation(f.owner, s.local_player_id);
	s.world.nation_set_max_building_level(f.owner, uint8_t(type::railroad), 12);
	f.level(p, type::railroad, 9);
	for(int i = 0; i < 3; ++i) {
		REQUIRE(f.can(0, type::railroad));
		command::begin_province_building_construction(s, f.owner, p, type::railroad);
	}
	for(int i = 0; i < 3; ++i) {
		f.level(p, type::railroad, i == 0 ? 10 : 9);
		auto* order = s.singleplayer_commands.front();
		REQUIRE(order);
		CHECK(command::try_execute_command(s, *order) == (i == 1));
		s.singleplayer_commands.pop();
	}
	CHECK(province::has_railroads_being_built(s, p));
	CHECK(f.can(1, type::railroad));
}

TEST_CASE("All construction paths observe positive declared maxima", "[building_state]") {
	sites f;
	auto& w = f.state->world;
	auto p = f.land[0];
	for(auto t : {type::railroad, type::bank, type::fort, type::naval_base, type::university}) {
		CAPTURE(int(t));
		w.nation_set_max_building_level(f.owner, uint8_t(t), 12);
		f.level(p, t, 9);
		auto& def = f.def(t);
		def.defined = false;
		CHECK(f.can(0, t));
		def.defined = true;
		for(int limit : {-1, 0, 8, 9, 10}) {
			def.max_level = limit;
			CHECK(f.can(0, t) == (limit <= 0 || limit > 9));
		}
		def.max_level = 8;
		CHECK(w.province_get_building_level(p, uint8_t(t)) == 9);
	}
	w.nation_set_combined_issue_rules(f.owner, issue_rule::build_railway | issue_rule::pop_build_factory);
	w.nation_set_owned_province_count(f.owner, 3);
	w.nation_set_is_civilized(f.owner, true);
	w.nation_set_private_investment(f.owner, 10000.f);
	w.nation_set_treasury(f.owner, 10000.f);
	w.nation_set_construction_spending(f.owner, 100);
	w.nation_set_capital(f.owner, p);
	f.level(f.land[1], type::railroad, 7);
	f.level(f.land[2], type::railroad, 8);
	w.province_set_modifier_values(f.land[1], sys::provincial_mod_offsets::min_build_railroad, 4.f);
	auto plans = economy::estimate_private_investment_province(*f.state, f.owner, 0.f);
	REQUIRE(plans.size() == size_t(1));
	CHECK(plans.front().province == f.land[1]);
	ai::update_ai_econ_construction(*f.state);
	for(int i = 0; i < 3; ++i)
		CHECK(province::has_railroads_being_built(*f.state, f.land[i]) == (i == 1));
	CHECK_FALSE(f.can(1, type::railroad));
	CHECK(economy::estimate_private_investment_province(*f.state, f.owner, 0.f).empty());
}

TEST_CASE("Capital railway triggers and grants select the same state and world limit", "[building_state]") {
	for(bool whole : {false, true}) for(bool limit : {false, true}) {
		CAPTURE(whole, limit);
		sites f;
		auto& s = *f.state;
		auto& w = s.world;
		constexpr auto rail = uint8_t(type::railroad);
		f.parse("rail = { type = infrastructure max_level = 12 }");
		f.add_state(f.region, f.other, 3, 1);
		w.nation_set_capital(f.owner, f.land[0]);
		w.nation_set_max_building_level(f.other, rail, 2);
		w.nation_set_max_building_level(w.create_nation(), rail, 15);
		f.level(f.land[0], type::railroad, 2);
		w.province_set_modifier_values(f.land[1], sys::provincial_mod_offsets::min_build_railroad, 11.f);
		auto order = w.force_create_province_building_construction(f.land[2], f.owner);
		w.province_building_construction_set_type(order, rail);
		using slot = trigger::slot_contents;
		parsers::scenario_building_context outer{s};
		parsers::error_handler errors("capital railway");
		std::string script = std::string("build_railway_in_capital = { in_whole_capital_state = ") + (whole ? "yes" : "no")
			+ " limit_to_world_greatest_level = " + (limit ? "yes" : "no") + " }";
		std::string condition = "can_" + script;
		parsers::token_generator test(condition.data(), condition.data() + condition.size());
		parsers::trigger_building_context tc(outer, slot::nation, slot::nation, slot::empty);
		auto key = parsers::make_trigger(test, errors, tc);
		parsers::token_generator grant(script.data(), script.data() + script.size());
		parsers::effect_building_context ec(outer, slot::nation, slot::nation, slot::empty);
		auto effect_key = parsers::make_effect(grant, errors, ec);
		INFO(errors.accumulated_errors);
		REQUIRE(errors.accumulated_errors.empty());
		auto id = trigger::to_generic(f.owner);
		auto eligible = [&]() { return trigger::evaluate(s, key, id, id, 0); };
		w.nation_set_is_civilized(f.owner, true);
		CHECK_FALSE(eligible());
		w.nation_set_is_civilized(f.owner, false);
		CHECK(eligible() == (whole || !limit));
		auto env = std::make_unique<fif::environment>();
		std::string error;
		env->report_error = [&](std::string_view e) { error += e; };
		fif::common_fif_environment(s, *env);
		fif::interpreter_stack stack;
		auto code = std::to_string(f.owner.index()) + " >nation_id " + fif_trigger::evaluate(s, key);
		fif::run_fif_interpreter(*env, code, stack);
		INFO(error);
		REQUIRE(error.empty());
		REQUIRE(stack.main_size() == size_t(2));
		CHECK(bool(stack.main_data_back(0)) == eligible());
		effect::execute(s, effect_key, id, id, 0, 1, 2);
		CHECK(w.province_get_building_level(f.land[0], rail) == (limit ? 2 : 3));
		CHECK(w.province_get_building_level(f.land[1], rail) == int(whole));
		CHECK(w.province_get_building_level(f.land[2], rail) == 0);
		CHECK(w.province_get_building_level(f.land[3], rail) == 0);
		w.province_set_nation_from_province_control(f.land[0], f.other);
		CHECK_FALSE(eligible());
		w.province_set_nation_from_province_control(f.land[0], f.owner);
		w.nation_set_max_building_level(f.other, rail, 0);
		CHECK(eligible());
		f.level(f.land[0], type::railroad, 12);
		CHECK_FALSE(eligible());
	}
}

TEST_CASE("Province build predicates use the correct nation in both interpreters", "[building_state]") {
	sites f;
	auto& s = *f.state;
	auto p = f.land[2];
	using slot = trigger::slot_contents;
	auto env = std::make_unique<fif::environment>();
	std::string error;
	env->report_error = [&](std::string_view e) { error += e; };
	fif::common_fif_environment(s, *env);
	parsers::scenario_building_context outer{s};
	for(bool from : {false, true}) {
		for(auto t : {type::railroad, type::fort, type::naval_base}) {
			CAPTURE(from, int(t));
			std::string script = "can_build_in_province = { building = ";
			script += t == type::railroad ? "railroad" : t == type::fort ? "fort" : "naval_base";
			script += " }";
			parsers::error_handler errors("province build");
			parsers::token_generator tokens(script.data(), script.data() + script.size());
			parsers::trigger_building_context tc(outer, slot::province, from ? slot::province : slot::nation, slot::nation);
			auto key = parsers::make_trigger(tokens, errors, tc);
			REQUIRE(errors.accumulated_errors.empty());
			s.world.nation_set_max_building_level(f.owner, uint8_t(t), 12);
			f.def(t).defined = true;
			f.def(t).max_level = 8;
			for(int level : {7, 8}) {
				f.level(p, t, uint8_t(level));
				auto nation = trigger::to_generic(f.owner);
				auto id = trigger::to_generic(p);
				CHECK(trigger::evaluate(s, key, id, from ? id : nation, nation) == (level == 7));
				fif::interpreter_stack stack;
				auto code = std::to_string(f.owner.index()) + " >nation_id " + (from ? "0 >province_id " : "")
					+ std::to_string(p.index()) + " >province_id " + fif_trigger::evaluate(s, key);
				fif::run_fif_interpreter(*env, code, stack);
				INFO(code);
				INFO(error);
				REQUIRE(error.empty());
				REQUIRE(stack.main_size() == size_t(from ? 4 : 3));
				CHECK(bool(stack.main_data_back(0)) == (level == 7));
			}
		}
	}
}

TEST_CASE("State eligibility cost for empty regions", "[.building_cost]") {
	for(size_t count : {3, 34}) {
		sites f(count);
		for(bool enabled : {false, true}) {
			f.def(type::university).one_per_state = enabled;
			int allowed = 0;
			auto start = std::chrono::steady_clock::now();
			for(int i = 0; i < 100000; ++i)
				allowed += f.can(i % count);
			auto ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count();
			CHECK(allowed == 100000);
			std::printf("%zu provinces, flag %d, %.1f ns/call\n", count, int(enabled), ns / 100000.);
		}
	}
}
} // namespace building_tests

TEST_CASE("The railroad gradient labels its physical ceiling in every packaged locale", "[rail_legend]") {
	building_tests::sites site(1);
	auto& state = *site.state;
	add_root(state.common_fs, NATIVE_M(PROJECT_ROOT));
	auto rail = uint8_t(economy::province_building_type::railroad);
	auto& def = state.economy_definitions.building_definitions[rail];
	state.world.nation_set_max_building_level(site.owner, rail, 9);
	for(auto locale : { "en-US", "es-ES", "de-DE", "fr-FR", "it-IT", "hu-HU", "ko-SK", "zh-CN", "ar-AR", "pl-PL", "ru-RU", "nl-NL" }) {
		CAPTURE(locale);
		state.reset_locale_pool();
		state.load_locale_strings(locale);
		REQUIRE(state.key_is_localized("aml_rr_s2"));
		for(int cap : {6, 10, 12, 0, 6}) {
			def.defined = true;
			def.max_level = cap;
			auto label = ui::railroad_ceiling_label::label(state);
			CAPTURE(cap, label);
			CHECK(label.find(std::to_string(cap ? cap : 255)) != std::string::npos);
			CHECK(label.find('$') == std::string::npos);
		}
		def.defined = false;
		CHECK(ui::railroad_ceiling_label::label(state).find("255") != std::string::npos);
	}
}
