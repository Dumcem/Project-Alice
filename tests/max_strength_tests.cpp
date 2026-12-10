#include "catch2/catch.hpp"
#include "culture.hpp"
#include "military_templates.hpp"
#include "parsers.hpp"
#include "serialization.hpp"

namespace {

struct max_strength_fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	parsers::scenario_building_context context{ *state };
	parsers::error_handler errors{ "max strength fixture" };
	dcon::nation_id owner = state->world.create_nation();
	dcon::nation_id control = state->world.create_nation();
	dcon::commodity_id fuel = add_fuel();
	dcon::unit_type_id land = parse_unit("army_base", "");
	dcon::unit_type_id sea = parse_unit("navy_base", "type = naval");
	dcon::unit_type_id infantry = parse_unit("infantry", "max_strength = 3");
	dcon::unit_type_id cruiser = parse_unit("cruiser", "type = naval max_strength = 100");
	dcon::unit_type_id carrier = parse_unit("carrier", "max_strength = 123 type = naval supply_cost = { fuel = 0.2 }");
	dcon::province_id port = state->world.create_province();

	dcon::commodity_id add_fuel() {
		auto good = state->world.create_commodity();
		context.map_of_commodity_names.emplace("fuel", good);
		return good;
	}

	dcon::unit_type_id parse_unit(std::string name, std::string_view fields) {
		std::string input(fields);
		input += " }";
		parsers::token_generator gen(input.data(), input.data() + input.size());
		auto type = state->military_definitions.unit_base_definitions.emplace_back(
			parsers::parse_unit_definition(gen, errors, context));
		context.map_of_unit_types.emplace(std::move(name), type);
		return type;
	}

	dcon::technology_id tech(std::string_view input) {
		auto id = state->world.create_technology();
		parsers::token_generator gen(input.data(), input.data() + input.size());
		parsers::tech_context research{ context, id };
		parsers::parse_technology_contents(gen, errors, research);
		return id;
	}

	dcon::invention_id invention(std::string_view input) {
		auto id = state->world.create_invention();
		parsers::token_generator gen(input.data(), input.data() + input.size());
		parsers::invention_context research{ context, id };
		parsers::parse_invention_contents(gen, errors, research);
		return id;
	}

	void initialize() {
		REQUIRE(errors.accumulated_errors.empty());
		auto& world = state->world;
		auto& military = state->military_definitions;
		military.base_army_unit = land;
		military.base_naval_unit = sea;
		auto count = uint32_t(military.unit_base_definitions.size());
		world.technology_resize_activate_unit(count);
		world.invention_resize_activate_unit(count);
		world.technology_resize_increase_building(economy::max_building_types);
		world.invention_resize_increase_building(economy::max_building_types);
		world.nation_resize_active_unit(count);
		world.nation_resize_unit_stats(count);
		world.nation_resize_active_technologies(world.technology_size());
		world.nation_resize_active_inventions(world.invention_size());
		world.nation_resize_modifier_values(sys::national_mod_offsets::count);
		world.nation_resize_unlocked_commodities(world.commodity_size());
		world.nation_resize_max_building_level(economy::max_building_types);
		world.province_resize_building_level(economy::max_building_types);
		world.province_resize_modifier_values(sys::provincial_mod_offsets::count);
		world.province_set_building_level(port, uint8_t(economy::province_building_type::naval_base), 1);
		state->defines.pop_size_per_regiment = 3000;
		state->defines.soldier_to_pop_damage = 1.0f;
		state->defines.reinforce_speed = 1.0f;
		for(auto nation : { owner, control }) {
			world.nation_set_modifier_values(nation, sys::national_mod_offsets::supply_consumption, 1.0f);
		}
		military::reset_unit_stats(*state);
		military::rebuild_unit_max_strengths(*state);
	}

	dcon::ship_id add_ship(dcon::nation_id nation, dcon::unit_type_id type) {
		auto& world = state->world;
		auto navy = world.create_navy();
		world.navy_set_controller_from_navy_control(navy, nation);
		world.force_create_navy_location(navy, port);
		auto ship = military::create_new_ship(*state, nation, type);
		world.force_create_navy_membership(ship, navy);
		world.ship_set_reinforcement_satisfaction(ship, 1.0f);
		return ship;
	}

	dcon::regiment_id add_regiment(dcon::nation_id nation, dcon::unit_type_id type) {
		auto& world = state->world;
		auto army = world.create_army();
		world.army_set_controller_from_army_control(army, nation);
		auto regiment = military::create_new_regiment(*state, nation, type);
		world.force_create_army_membership(regiment, army);
		return regiment;
	}
};

}

TEST_CASE("Carrier capacity research preserves current strength and changes combat endurance", "[max_strength]") {
	max_strength_fixture f;
	std::array innovations{
		f.invention("effect = { carrier = { max_strength = 7 } } }"),
		f.invention("effect = { carrier = { max_strength = 10 } } }"),
		f.invention("effect = { carrier = { max_strength = 8 } } }"),
		f.invention("effect = { carrier = { max_strength = 8 supply_cost = { fuel = 0.1 } } } }") };
	f.initialize();
	auto& world = f.state->world;
	auto existing = f.add_ship(f.owner, f.carrier);
	auto damaged = f.add_ship(f.owner, f.carrier);
	auto control = f.add_ship(f.control, f.carrier);
	auto cruiser = f.add_ship(f.owner, f.cruiser);
	world.ship_set_strength(damaged, 0.5f);

	for(size_t i = 0; i < innovations.size(); ++i) {
		culture::apply_invention(*f.state, f.owner, innovations[i]);
		float maximum = std::array{ 130.0f, 140.0f, 148.0f, 156.0f }[i];
		CHECK(military::unit_max_strength(*f.state, f.owner, f.carrier) == maximum);
		CHECK(world.ship_get_strength(existing) * maximum == Approx(123.0f));
		CHECK(world.ship_get_strength(damaged) * maximum == Approx(61.5f));
	}
	culture::apply_invention(*f.state, f.owner, innovations.back());
	CHECK(military::unit_max_strength(*f.state, f.owner, f.carrier) == 156.0f);
	CHECK(world.ship_get_strength(control) == 1.0f);
	CHECK(military::unit_max_strength(*f.state, f.owner, f.cruiser) == 100.0f);

	auto new_carrier = f.add_ship(f.owner, f.carrier);
	CHECK(world.ship_get_strength(new_carrier) == 1.0f);
	CHECK(military::ship_take_combat_strength_damage(*f.state, new_carrier, 0.2f) == Approx(0.2f));
	CHECK(military::ship_take_combat_strength_damage(*f.state, control, 0.2f) == Approx(0.2f));
	CHECK(military::ship_take_combat_strength_damage(*f.state, cruiser, 0.2f) == Approx(0.2f));
	CHECK(world.ship_get_strength(new_carrier) * 156.0f == Approx(136.0f));
	CHECK(world.ship_get_strength(control) * 123.0f == Approx(103.0f));
	CHECK(world.ship_get_strength(cruiser) == Approx(0.8f));
	CHECK(military::ship_take_combat_strength_damage(*f.state, damaged, 0.2f) == Approx(0.2f));
	CHECK(world.ship_get_strength(damaged) * 156.0f == Approx(41.5f));

	military::repair_ships(*f.state);
	CHECK(world.ship_get_strength(new_carrier) * 156.0f > 136.0f);
	CHECK(world.ship_get_strength(damaged) * 156.0f > 41.5f);
	CHECK(world.ship_get_strength(control) * 123.0f > 103.0f);
	for(int day = 0; day < 28; ++day) {
		military::repair_ships(*f.state);
	}
	CHECK(world.ship_get_strength(new_carrier) == 1.0f);
	CHECK(world.ship_get_strength(damaged) == 1.0f);
	CHECK(world.ship_get_strength(control) == 1.0f);

	auto upkeep = [&](dcon::nation_id nation, dcon::ship_id ship) {
		float fuel = 0.0f;
		military::accumulate_subunit_daily_goods_requirements<military::unit_consumption_type::supply>(*f.state, nation, ship,
			[&](dcon::commodity_id commodity, float quantity) {
				CHECK(commodity == f.fuel);
				fuel += quantity;
			});
		return fuel;
	};
	CHECK(upkeep(f.owner, new_carrier) == Approx(0.3f));
	CHECK(upkeep(f.control, control) == Approx(0.2f));

	f.state->defines.naval_low_supply_damage_days_delay = 1;
	f.state->defines.naval_low_supply_damage_min_str = 0.0f;
	f.state->defines.naval_low_supply_damage_supply_status = 0.75f;
	f.state->defines.naval_low_supply_damage_per_day = 5.0f;
	for(auto ship : { new_carrier, control }) {
		world.ship_set_days_low_supply(ship, 1);
		world.ship_set_supply_satisfaction(ship, 0.0f);
	}
	military::apply_daily_attrition(*f.state);
	CHECK(world.ship_get_strength(new_carrier) * 156.0f == Approx(148.2f));
	CHECK(world.ship_get_strength(control) * 123.0f == Approx(116.85f));

	culture::remove_invention(*f.state, f.owner, innovations[1]);
	CHECK(military::unit_max_strength(*f.state, f.owner, f.carrier) == 146.0f);
	CHECK(world.ship_get_strength(new_carrier) == 1.0f);
	CHECK(military::ship_take_combat_strength_damage(*f.state, new_carrier, 2.0f) == Approx(1.46f));
	CHECK(world.ship_get_strength(new_carrier) == 0.0f);
}

TEST_CASE("Land capacity preserves nominal losses and queued recruits without changing POP recruitment", "[max_strength]") {
	max_strength_fixture f;
	auto increase = f.tech("army_base = { max_strength = 3 } }");
	f.initialize();
	auto& state = *f.state;
	auto& world = state.world;
	auto regiment = f.add_regiment(f.owner, f.infantry);
	auto control = f.add_regiment(f.control, f.infantry);
	auto pop = world.create_pop();
	auto control_pop = world.create_pop();
	world.pop_set_size(pop, 8000.0f);
	world.pop_set_size(control_pop, 8000.0f);
	world.force_create_regiment_source(regiment, pop);
	world.force_create_regiment_source(control, control_pop);

	CHECK(military::regiment_troop_count(state, regiment) == 3000.0f);
	world.regiment_set_strength(regiment, 0.8f);
	world.regiment_set_total_pending_reinforcement(regiment, 0.1f);
	culture::apply_technology(state, f.owner, increase);
	CHECK(military::unit_max_strength(state, f.owner, f.infantry) == 6.0f);
	CHECK(military::unit_max_strength(state, f.owner, f.cruiser) == 100.0f);
	CHECK(military::regiment_troop_count(state, regiment) == Approx(2400.0f));
	CHECK(world.regiment_get_total_pending_reinforcement(regiment) == Approx(0.05f));
	CHECK(world.pop_get_size(pop) == 8000.0f);
	CHECK(world.regiment_get_pop_from_regiment_source(regiment) == pop);
	military::reinforce_regiments(state);
	CHECK(military::regiment_troop_count(state, regiment) == Approx(2700.0f));
	CHECK(military::regiment_troop_count(state, control) == 3000.0f);
	CHECK(military::regiment_take_str_damage<military::regiment_dmg_source::combat>(state, regiment, 0.1f) == Approx(0.1f));
	CHECK(military::regiment_troop_count(state, regiment) == Approx(2400.0f));
	military::apply_regiment_damage(state);
	CHECK(world.pop_get_size(pop) == Approx(7700.0f));
	CHECK(world.pop_get_size(control_pop) == 8000.0f);
	CHECK(world.regiment_get_pop_from_regiment_source(regiment) == pop);
	culture::remove_technology(state, f.owner, increase);
	CHECK(world.regiment_get_strength(regiment) == Approx(0.8f));
}

TEST_CASE("Maximum strength source data survives saves and repeated reconstruction", "[max_strength]") {
	max_strength_fixture f;
	auto tech = f.tech("navy_base = { max_strength = 7 } carrier = { max_strength = -200 } }");
	auto recovery = f.invention("effect = { carrier = { max_strength = 81 } } }");
	f.initialize();
	auto ship = f.add_ship(f.owner, f.carrier);
	culture::apply_technology(*f.state, f.owner, tech);
	CHECK(military::unit_max_strength(*f.state, f.owner, f.carrier) == 1.0f);
	REQUIRE(f.state->military_definitions.reported_unit_max_strength_floor[f.carrier.index()]);
	culture::apply_invention(*f.state, f.owner, recovery);
	CHECK(military::unit_max_strength(*f.state, f.owner, f.carrier) == 11.0f);
	CHECK(military::unit_max_strength(*f.state, f.owner, f.cruiser) == 107.0f);
	CHECK(f.state->world.ship_get_strength(ship) == Approx(1.0f / 11.0f));

	auto layout = sys::sizeof_scenario_section(*f.state);
	std::vector<uint8_t> scenario(layout.total_size);
	auto end = sys::write_scenario_section(scenario.data(), *f.state);
	REQUIRE(end == scenario.data() + scenario.size());
	auto restored = std::make_unique<sys::state>();
	REQUIRE(sys::read_scenario_section(scenario.data(), end, *restored) == end);
	auto& original_maximum = f.state->military_definitions.unit_base_definitions[f.carrier].max_strength;
	original_maximum += 1.0f;
	std::vector<uint8_t> changed(layout.total_size);
	REQUIRE(sys::write_scenario_section(changed.data(), *f.state) == changed.data() + changed.size());
	CHECK_FALSE(std::equal(scenario.begin() + layout.checksum_offset, scenario.end(), changed.begin() + layout.checksum_offset));
	original_maximum -= 1.0f;
	std::vector<uint8_t> save(sys::sizeof_save_section(*f.state));
	auto save_end = sys::write_save_section(save.data(), *f.state);
	REQUIRE(sys::read_save_section(save.data(), save_end, *restored) == save_end);
	for(int i = 0; i < 2; ++i) {
		military::rebuild_unit_max_strengths(*restored);
		CHECK(military::unit_max_strength(*restored, f.owner, f.carrier) == 11.0f);
		CHECK(restored->world.ship_get_strength(ship) == Approx(1.0f / 11.0f));
	}

	std::vector<uint8_t> mp_state(sys::sizeof_entire_mp_state(*f.state));
	auto mp_end = sys::write_entire_mp_state(mp_state.data(), *f.state);
	REQUIRE(mp_end == mp_state.data() + mp_state.size());
	REQUIRE(sys::read_entire_mp_state(mp_state.data(), mp_end, *restored) == mp_end);
	military::rebuild_unit_max_strengths(*restored);
	CHECK(military::unit_max_strength(*restored, f.owner, f.carrier) == 11.0f);
	CHECK(restored->world.ship_get_strength(ship) == Approx(1.0f / 11.0f));

	auto omitted = f.parse_unit("omitted", "type = naval");
	auto zero = f.parse_unit("zero", "type = naval max_strength = 0");
	auto invalid = f.parse_unit("invalid", "max_strength = 3000000");
	CHECK(military::unit_max_strength(*f.state, f.control, omitted) == 100.0f);
	CHECK(military::unit_max_strength(*f.state, f.control, zero) == 1.0f);
	CHECK_FALSE(f.state->military_definitions.unit_base_definitions[invalid].has_max_strength);
	CHECK(f.errors.accumulated_errors.find("Invalid max_strength") != std::string::npos);
}
