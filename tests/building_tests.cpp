#include "catch2/catch.hpp"
#include "modifiers.hpp"
#include "province_building_icons.hpp"
#include "parsers.hpp"
#include "serialization.hpp"
#include "system_state.hpp"

namespace building_tests {
using type = economy::province_building_type;

struct fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	dcon::nation_id owner = state->world.create_nation();
	dcon::nation_id other = state->world.create_nation();
	std::array<dcon::province_id, 34> land;
	dcon::province_id sea;

	fixture() {
		for(auto& p : land)
			p = state->world.create_province();
		sea = state->world.create_province();
		state->province_definitions.first_sea_province = sea;
		state->defines.alice_naval_base_port_supply_capacity = 0.f;
		resize();
		for(auto p : land) {
			state->world.province_set_nation_from_province_ownership(p, owner);
			state->world.province_set_nation_from_province_control(p, owner);
		}
	}

	void resize() {
		state->world.province_resize_building_level(economy::max_building_types);
		state->world.nation_resize_max_building_level(economy::max_building_types);
		state->world.province_resize_modifier_values(sys::provincial_mod_offsets::count);
		state->world.nation_resize_modifier_values(sys::national_mod_offsets::count);
	}

	void parse(std::string_view input) {
		parsers::scenario_building_context context{ *state };
		parsers::error_handler err{ "building fixture" };
		parsers::token_generator gen(input.data(), input.data() + input.size());
		parsers::parse_building_file(gen, err, context);
		INFO(err.accumulated_errors);
		REQUIRE(err.accumulated_errors.empty());
	}

	void reload() {
		auto restored = std::make_unique<sys::state>();
		std::vector<uint8_t> scenario(sys::sizeof_scenario_section(*state).total_size);
		auto end = sys::write_scenario_section(scenario.data(), *state);
		REQUIRE(end == scenario.data() + scenario.size());
		REQUIRE(sys::read_scenario_section(scenario.data(), end, *restored) == end);
		std::vector<uint8_t> save(sys::sizeof_save_section(*state));
		end = sys::write_save_section(save.data(), *state);
		REQUIRE(end == save.data() + save.size());
		REQUIRE(sys::read_save_section(save.data(), end, *restored) == end);
		state = std::move(restored);
		resize();
	}

	auto& def(type t) { return state->economy_definitions.building_definitions[uint8_t(t)]; }
	void level(dcon::province_id p, type t, uint8_t value) {
		state->world.province_set_building_level(p, uint8_t(t), value);
	}
	void check(float first, float second = 0.f) {
		sys::repopulate_modifier_effects(*state);
		auto key = sys::national_mod_offsets::research_points_modifier;
		CHECK(state->world.nation_get_modifier_values(owner, key) == Approx(first).margin(1.e-7));
		CHECK(state->world.nation_get_modifier_values(other, key) == Approx(second).margin(1.e-7));
	}
};

TEST_CASE("Provincial buildings retain national-only modifiers through rebuild and reload", "[building_modifiers]") {
	for(int i : {1, 2, 3}) {
		CAPTURE(i);
		fixture f;
		auto rate = float(i) / 1000.f;
		f.parse("college = { type = university icon = 3 research_points_modifier = 0.00" + std::to_string(i) + " }");
		auto m = f.def(type::university).province_modifier;
		REQUIRE(m);
		CHECK(f.state->world.modifier_get_icon(m) == 3);
		CHECK(f.state->world.modifier_get_name(m) == f.def(type::university).name);
		auto a = f.land[0], b = f.land[1], c = f.land[32];
		f.check(0.f);
		f.level(a, type::university, 1);
		f.level(b, type::university, 2);
		f.check(3 * rate);
		f.check(3 * rate);
		f.level(b, type::university, 0);
		f.level(c, type::university, 2);
		f.check(3 * rate);
		f.reload();
		f.check(3 * rate);
		f.state->world.province_set_nation_from_province_control(c, f.other);
		f.check(3 * rate);
		f.state->world.province_set_nation_from_province_control(c, {});
		f.check(3 * rate);
		f.state->world.province_set_nation_from_province_ownership(c, f.other);
		f.check(rate, 2 * rate);
		f.state->world.province_set_nation_from_province_ownership(c, {});
		f.state->world.province_set_nation_from_province_ownership(f.sea, f.owner);
		f.level(f.sea, type::university, 8);
		f.state->world.province_set_nation_from_province_ownership(b, f.other);
		f.level(b, type::university, 2);
		f.check(rate, 2 * rate);
		f.level(b, type::university, 0);
		f.level(a, type::university, 7);
		f.check(7 * rate);
		f.level(a, type::university, 8);
		f.check(8 * rate);
		f.level(a, type::university, 0);
		f.check(0.f);
	}
}

TEST_CASE("Empty, local and mixed building modifiers use independent channels", "[building_modifiers]") {
	fixture f;
	auto before = f.state->world.modifier_size();
	f.parse("fort = { type = fort } track = { type = infrastructure infrastructure = 0.2 } "
		"bank = { type = bank local_rgo_output = 0.221 } port = { type = naval_base local_ship_build = -0.10 } "
		"academy = { type = university local_rgo_output = 0.02 research_points_modifier = 0.003 }");
	CHECK_FALSE(f.def(type::fort).province_modifier);
	CHECK_FALSE(f.def(type::railroad).province_modifier);
	CHECK(f.def(type::railroad).infrastructure == Approx(0.2));
	CHECK(f.state->world.modifier_size() == before + 3);
	auto a = f.land[0], b = f.land[1];
	f.level(a, type::bank, 2);
	f.level(a, type::naval_base, 1);
	f.level(b, type::university, 2);
	f.check(0.006f);
	auto& w = f.state->world;
	CHECK(w.province_get_modifier_values(a, sys::provincial_mod_offsets::local_rgo_output) == Approx(0.442));
	CHECK(w.province_get_modifier_values(a, sys::provincial_mod_offsets::local_ship_build) == Approx(-0.1));
	CHECK(w.province_get_modifier_values(b, sys::provincial_mod_offsets::local_rgo_output) == Approx(0.04));
}
TEST_CASE("Masked national effects accumulate each eligible province once", "[building_modifiers]") {
	fixture f;
	f.parse("college = { type = university research_points_modifier = 0.001 } "
		"bank = { type = bank research_points_modifier = 0.002 land_supply_speed_mul = 1.25 }");
	auto& w = f.state->world;
	auto& defs = f.state->national_definitions;
	defs.land_province = f.def(type::university).province_modifier;
	for(int count : {1, 2, 4, 8, 34}) {
		CAPTURE(count);
		for(int i = 0; i < 34; ++i)
			w.province_set_nation_from_province_ownership(f.land[i], i < count ? f.owner : f.other);
		f.check(count * 0.001f, (34 - count) * 0.001f);
	}

	// Start at zero for the other owner. Interleave both owners, disabled
	// lanes and an unowned province. Include the scaled building path.
	defs.land_province = {};
	defs.coastal = f.def(type::bank).province_modifier;
	for(int i : {0, 2, 3, 5, 32, 33})
		w.province_set_is_coast(f.land[i], true);
	for(int i : {1, 3, 33})
		w.province_set_nation_from_province_ownership(f.land[i], f.other);
	w.province_set_nation_from_province_ownership(f.land[5], {});
	// National reset uses cached counts to seed multiplicative identities.
	w.nation_set_owned_province_count(f.owner, 30);
	w.nation_set_owned_province_count(f.other, 3);
	f.level(f.land[0], type::university, 2);
	f.level(f.land[1], type::university, 1);
	for(int pass = 0; pass < 2; ++pass) {
		f.check(0.008f, 0.005f);
		CHECK(w.nation_get_modifier_values(f.owner, sys::national_mod_offsets::land_supply_speed_mul) == Approx(1.953125));
		CHECK(w.nation_get_modifier_values(f.other, sys::national_mod_offsets::land_supply_speed_mul) == Approx(1.5625));
	}
	for(auto p : f.land)
		w.province_set_is_coast(p, false);
	f.check(0.002f, 0.001f);
	CHECK(w.nation_get_modifier_values(f.owner, sys::national_mod_offsets::land_supply_speed_mul) == Approx(1.f));
}
} // namespace building_tests

TEST_CASE("Building sprites follow their declarations and available frames", "[building_icons]") {
	using namespace ui::building_icons;
	for(auto slot : {"build_icon3", "build_icon4", "build_icon_bank", "build_icon_university"}) {
		CHECK(identify(slot, "gfx_province_bank_strip") == kind::bank);
		CHECK(identify(slot, "gfx_province_university_strip") == kind::university);
		CHECK(identify(slot, "") == kind::unknown);
	}
	CHECK(identify("build_icon2", "gfx_province_infra_strip") == kind::unknown);
	CHECK(identify("build_icon3", "custom") == kind::unknown);
	CHECK(identify("build_icon_bank", "custom") == kind::bank);
	CHECK(identify("build_icon_university", "custom") == kind::university);
	for(uint8_t i = 0; i <= 8; ++i) {
		CHECK(level_frame(i, 9) == i);
		CHECK(level_frame(i, 7) == (i <= 6 ? i : 6));
	}
	CHECK(level_frame(8, 0) == 0);
	CHECK(level_frame(9, 9) == 8);
	for(auto level : std::array<uint8_t, 5>{10, 12, 16, 127, 254}) {
		CHECK(level_frame(level, 9) == 8);
		CHECK(level_frame(level, uint8_t(level + 1)) == level);
	}
	CHECK(level_frame(255, 255) == 254);
}
