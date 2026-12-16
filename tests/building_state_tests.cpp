#include <chrono>
#include <cstdio>
#include <filesystem>
#include "ai_economy.hpp"
#include "commands.hpp"
#include "construction.hpp"
#include "nations.hpp"
#include "province.hpp"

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
	province::change_province_owner(*f.state, f.land[4], f.owner);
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
