#include "catch2/catch.hpp"
#include "ai_economy.hpp"
#include "culture.hpp"
#include "economy.hpp"
#include "logistics.hpp"
#include "military_templates.hpp"
#include "parsers.hpp"
#include "serialization.hpp"
#include "system_state.hpp"

namespace economy {
float combined_government_stockpile_demand(sys::state& state, dcon::market_id market, dcon::commodity_id commodity);
}

namespace {

struct research_supply_fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	parsers::scenario_building_context context{ *state };
	parsers::error_handler errors{ "research supply fixture" };
	dcon::nation_id owner = state->world.create_nation();
	dcon::nation_id other = state->world.create_nation();
	dcon::commodity_id grain = add_good("grain");
	dcon::commodity_id cars = add_good("automobiles");
	dcon::commodity_id fuel = add_good("fuel");
	dcon::commodity_id steel = add_good("steel");
	dcon::unit_type_id land = add_unit("army_base", "");
	dcon::unit_type_id naval = add_unit("navy_base", "");
	dcon::unit_type_id infantry = add_unit("infantry");
	dcon::unit_type_id guard = add_unit("guard");
	dcon::unit_type_id engineer = add_unit("engineer");
	dcon::unit_type_id irregular = add_unit("irregular");
	dcon::unit_type_id cavalry = add_unit("cavalry");
	dcon::unit_type_id ship_type = add_unit("cruiser", "type = naval build_cost = { steel = 3 }");

	dcon::commodity_id add_good(std::string name) {
		auto good = state->world.create_commodity();
		context.map_of_commodity_names.emplace(std::move(name), good);
		return good;
	}

	dcon::unit_type_id add_unit(std::string name,
			std::string_view fields = "supply_cost = { grain = 1 } build_cost = { steel = 2 }") {
		std::string input(fields);
		input += " }";
		parsers::token_generator gen(input.data(), input.data() + input.size());
		auto unit = state->military_definitions.unit_base_definitions.emplace_back(
			parsers::parse_unit_definition(gen, errors, context));
		context.map_of_unit_types.emplace(std::move(name), unit);
		return unit;
	}

	dcon::technology_id parse_tech(std::string_view input) {
		auto id = state->world.create_technology();
		parsers::token_generator gen(input.data(), input.data() + input.size());
		parsers::tech_context research{ context, id };
		parsers::parse_technology_contents(gen, errors, research);
		return id;
	}

	dcon::invention_id parse_invention(std::string_view input) {
		auto id = state->world.create_invention();
		parsers::token_generator gen(input.data(), input.data() + input.size());
		parsers::invention_context research{ context, id };
		parsers::parse_invention_contents(gen, errors, research);
		return id;
	}

	dcon::invention_id motorization() {
		return parse_invention(R"(
			effect = {
				infantry = { supply_cost = { automobiles = 0.05 fuel = 0.10 } }
				guard = { supply_cost = { automobiles = 0.05 fuel = 0.10 } }
				engineer = { supply_cost = { automobiles = 0.05 fuel = 0.10 } }
				irregular = { supply_cost = { automobiles = 0.05 fuel = 0.10 } }
			}
		})");
	}

	void initialize() {
		REQUIRE(errors.accumulated_errors.empty());
		auto& world = state->world;
		auto& military = state->military_definitions;
		military.base_army_unit = land;
		military.base_naval_unit = naval;
		auto units = uint32_t(military.unit_base_definitions.size());
		world.technology_resize_activate_unit(units);
		world.invention_resize_activate_unit(units);
		world.technology_resize_increase_building(economy::max_building_types);
		world.invention_resize_increase_building(economy::max_building_types);
		world.nation_resize_active_unit(units);
		world.nation_resize_unit_stats(units);
		world.nation_resize_active_technologies(world.technology_size());
		world.nation_resize_active_inventions(world.invention_size());
		world.nation_resize_modifier_values(sys::national_mod_offsets::count);
		world.nation_resize_unlocked_commodities(world.commodity_size());
		world.nation_resize_max_building_level(economy::max_building_types);
		state->defines.pop_size_per_regiment = 3000;
		world.for_each_nation([&](dcon::nation_id nation) {
			world.nation_set_modifier_values(nation, sys::national_mod_offsets::supply_consumption, 1.0f);
			world.nation_set_land_supply_consumption(nation, 100);
			world.nation_set_land_spending(nation, 100);
			world.nation_set_last_base_budget(nation, 1000.0f);
		});
	}

	dcon::market_id add_market(dcon::nation_id nation) {
		auto& world = state->world;
		auto market = world.create_market();
		auto zone = world.create_state_instance();
		world.force_create_local_market(market, zone);
		world.force_create_state_control(zone, nation);
		world.for_each_commodity([&](dcon::commodity_id good) {
			world.market_set_price(market, good, 1.0f);
			world.market_set_government_stockpile_demand_weights(market, good, 1.0f);
		});
		return market;
	}

	dcon::army_id add_army(dcon::nation_id nation) {
		auto army = state->world.create_army();
		state->world.army_set_controller_from_army_control(army, nation);
		return army;
	}

	dcon::regiment_id add_regiment(dcon::army_id army, dcon::unit_type_id type, float strength = 1.0f) {
		auto& world = state->world;
		auto regiment = world.create_regiment();
		world.regiment_set_type(regiment, type);
		world.regiment_set_strength(regiment, strength);
		world.force_create_army_membership(regiment, army);
		return regiment;
	}
};

struct supply_commodity_order {
	bool operator()(dcon::commodity_id a, dcon::commodity_id b) const { return a.index() < b.index(); }
};

std::map<dcon::commodity_id, float, supply_commodity_order> research_basket(sys::state const& state, dcon::nation_id nation, dcon::unit_type_id type) {
	std::map<dcon::commodity_id, float, supply_commodity_order> basket;
	military::for_each_unit_commodity_cost<military::unit_consumption_type::supply>(state, nation, type,
		[&](dcon::commodity_id good, float quantity) {
			CHECK(basket.emplace(good, quantity).second);
		});
	return basket;
}

}

TEST_CASE("Military upkeep falls back to the base basket without research groups", "[research_supply]") {
	research_supply_fixture f;
	auto tech = f.parse_tech("infantry = { attack = 1 } }");
	f.initialize();
	culture::apply_technology(*f.state, f.owner, tech);
	military::rebuild_national_supply_costs(*f.state);
	CHECK(f.state->military_definitions.national_supply_costs.empty());

	auto army = f.add_army(f.owner);
	auto regiment = f.add_regiment(army, f.infantry);
	float grain_demand = 0.0f;
	military::accumulate_subunit_daily_goods_requirements<military::unit_consumption_type::supply>(*f.state, f.owner, regiment,
		[&](dcon::commodity_id good, float amount) {
			CHECK(good == f.grain);
			grain_demand += amount;
		});
	CHECK(grain_demand == Approx(1.0f));
	CHECK(f.state->world.nation_get_unit_stats(f.owner, f.infantry).attack_or_gun_power == Approx(1.0f));
}

TEST_CASE("Supply research impacts national unit types and composes through removal and reconstruction", "[research_supply]") {
	research_supply_fixture f;
	auto tech = f.parse_tech("infantry = { supply_cost = { grain = -0.25 automobiles = 0.2 } } }");
	auto land = f.parse_tech("army_base = { supply_cost = { grain = 0.125 } } }");
	auto naval = f.parse_tech("navy_base = { supply_cost = { fuel = 0.25 } } }");
	auto invention = f.motorization();
	f.initialize();

	culture::apply_technology(*f.state, f.owner, tech);
	culture::apply_technology(*f.state, f.owner, land);
	culture::apply_technology(*f.state, f.owner, naval);
	culture::apply_invention(*f.state, f.owner, invention);
	culture::apply_invention(*f.state, f.owner, invention);
	CHECK(research_basket(*f.state, f.owner, f.infantry).at(f.grain) == Approx(0.875f));
	CHECK(research_basket(*f.state, f.owner, f.infantry).at(f.cars) == Approx(0.25f));
	CHECK(research_basket(*f.state, f.owner, f.guard).at(f.grain) == Approx(1.125f));
	CHECK(research_basket(*f.state, f.owner, f.guard).at(f.cars) == Approx(0.05f));
	CHECK(research_basket(*f.state, f.owner, f.ship_type).at(f.fuel) == Approx(0.25f));
	CHECK_FALSE(research_basket(*f.state, f.owner, f.cavalry).contains(f.cars));
	CHECK(research_basket(*f.state, f.other, f.infantry).size() == size_t{ 1 });
	CHECK(research_basket(*f.state, f.other, f.ship_type).empty());

	culture::remove_invention(*f.state, f.owner, invention);
	CHECK(research_basket(*f.state, f.owner, f.infantry).at(f.cars) == Approx(0.2f));
	CHECK_FALSE(research_basket(*f.state, f.owner, f.guard).contains(f.cars));
	culture::remove_technology(*f.state, f.owner, tech);
	military::rebuild_national_supply_costs(*f.state);
	auto rebuilt = research_basket(*f.state, f.owner, f.infantry);
	military::rebuild_national_supply_costs(*f.state);
	CHECK(research_basket(*f.state, f.owner, f.infantry) == rebuilt);
	CHECK(rebuilt.size() == size_t{ 1 });
	CHECK(rebuilt.at(f.grain) == Approx(1.125f));
}

TEST_CASE("Motorization adds two commodities to actual army market demand", "[research_supply]") {
	research_supply_fixture f;
	auto invention = f.motorization();
	auto technology = f.parse_tech("infantry = { supply_consumption = 0.25 } }");
	f.initialize();
	auto& world = f.state->world;
	CHECK(world.commodity_get_unit_supply_commodity(f.cars));
	CHECK(world.commodity_get_unit_supply_commodity(f.fuel));
	CHECK(world.commodity_get_unit_supply_and_build_commodity(f.cars));
	CHECK_FALSE(world.commodity_get_unit_build_commodity(f.cars));
	world.nation_resize_unit_supply_and_build_commodity_float_buffer_1(world.unit_supply_and_build_commodity_size());
	world.market_resize_price(world.commodity_size());
	world.market_resize_army_demand(world.commodity_size());
	world.market_resize_government_stockpile_demand_weights(world.commodity_size());
	auto owner_market = f.add_market(f.owner);
	auto other_market = f.add_market(f.other);
	auto army = f.add_army(f.owner);
	for(auto type : { f.infantry, f.guard, f.engineer, f.irregular, f.cavalry }) {
		f.add_regiment(army, type);
		f.add_regiment(f.add_army(f.other), type);
	}

	economy::populate_army_consumption(*f.state);
	CHECK(world.market_get_army_demand(owner_market, f.grain) == Approx(7.5f));
	CHECK(world.market_get_army_demand(owner_market, f.cars) == Approx(0.0f));
	CHECK(world.market_get_army_demand(owner_market, f.fuel) == Approx(0.0f));

	culture::apply_invention(*f.state, f.owner, invention);
	economy::populate_army_consumption(*f.state);
	CHECK(world.market_get_army_demand(owner_market, f.grain) == Approx(7.5f));
	CHECK(world.market_get_army_demand(owner_market, f.cars) == Approx(0.30f));
	CHECK(world.market_get_army_demand(owner_market, f.fuel) == Approx(0.60f));
	CHECK(world.market_get_army_demand(other_market, f.cars) == Approx(0.0f));
	CHECK(world.market_get_army_demand(other_market, f.fuel) == Approx(0.0f));
	CHECK(world.market_get_army_demand(owner_market, f.steel) == Approx(0.0f));

	world.nation_resize_stockpile_targets(world.commodity_size());
	world.nation_set_owned_province_count(f.owner, 1);
	world.nation_set_owned_province_count(f.other, 1);
	ai::update_stockpile_targets(*f.state);
	CHECK(world.nation_get_stockpile_targets(f.owner, f.cars) == Approx(219.0f));
	CHECK(world.nation_get_stockpile_targets(f.owner, f.fuel) == Approx(438.0f));
	CHECK(world.nation_get_stockpile_targets(f.other, f.fuel) == Approx(0.0f));

	culture::apply_technology(*f.state, f.owner, technology);
	world.nation_set_modifier_values(f.owner, sys::national_mod_offsets::supply_consumption, 0.75f);
	economy::populate_army_consumption(*f.state);
	CHECK(world.market_get_army_demand(owner_market, f.cars) == Approx(0.24375f));
	CHECK(world.market_get_army_demand(owner_market, f.fuel) == Approx(0.4875f));
	CHECK(world.market_get_army_demand(owner_market, f.grain) == Approx(6.0f));
	culture::remove_invention(*f.state, f.owner, invention);
	economy::populate_army_consumption(*f.state);
	CHECK(world.market_get_army_demand(owner_market, f.cars) == Approx(0.0f));
	CHECK(world.market_get_army_demand(owner_market, f.fuel) == Approx(0.0f));
}

TEST_CASE("Net upkeep is floored per commodity after research composition", "[research_supply]") {
	research_supply_fixture f;
	auto unit = f.add_unit("test_unit", "supply_cost = { grain = 0.10 }");
	auto exact = f.parse_tech("test_unit = { supply_cost = { grain = -0.10 } } }");
	auto deficit = f.parse_tech("test_unit = { supply_cost = { grain = -0.15 fuel = -0.20 } } }");
	auto addition = f.parse_invention("effect = { test_unit = { supply_cost = { grain = 0.10 } } } }");
	f.initialize();

	auto& world = f.state->world;
	world.nation_resize_unit_supply_and_build_commodity_float_buffer_1(world.unit_supply_and_build_commodity_size());
	world.nation_resize_stockpile_targets(world.commodity_size());
	world.nation_set_owned_province_count(f.owner, 1);
	world.market_resize_price(world.commodity_size());
	world.market_resize_army_demand(world.commodity_size());
	world.market_resize_navy_demand(world.commodity_size());
	world.market_resize_government_construction_demand(world.commodity_size());
	world.market_resize_government_stockpile_demand(world.commodity_size());
	world.market_resize_government_stockpile_demand_weights(world.commodity_size());
	world.army_resize_unit_supply_commodity_float_buffer_2(world.unit_supply_commodity_size());
	world.army_resize_unit_build_commodity_float_buffer_2(world.unit_build_commodity_size());
	auto market = f.add_market(f.owner);
	auto army = f.add_army(f.owner);
	auto regiment = f.add_regiment(army, unit);
	world.regiment_set_last_required_supply_percent_base_cost(regiment, 1.0f);
	world.army_supply_route_resize_buffered_supply_goods(world.unit_supply_commodity_size());
	world.army_supply_route_resize_buffered_reinforcement_goods(world.unit_build_commodity_size());
	auto route = world.force_create_army_supply_route(army, market);
	auto path = world.force_create_supply_route_path(world.create_province(), market);
	world.force_create_army_route_path(route, path);
	world.army_supply_route_set_is_active(route, true);
	world.supply_route_path_set_throughput(path, 1.0f);
	auto grain_supply = world.commodity_get_unit_supply_commodity(f.grain);
	auto fuel_supply = world.commodity_get_unit_supply_commodity(f.fuel);
	world.army_supply_route_set_buffered_supply_goods(route, fuel_supply, 0.2f);

	auto verify_consumers = [&](float grain, float satisfaction) {
		world.army_set_unit_supply_commodity_float_buffer_2(army, grain_supply, grain);
		world.army_supply_route_set_buffered_supply_goods(route, grain_supply, grain * 0.5f);
		economy::populate_army_consumption(*f.state);
		ai::update_stockpile_targets(*f.state);
		logistics::update_unit_commodity_satisfaction(*f.state, army);
		CHECK(world.market_get_army_demand(market, f.grain) == Approx(grain * 1.5f));
		CHECK(economy::combined_government_stockpile_demand(*f.state, market, f.grain) == Approx(grain * 1.5f));
		CHECK(world.nation_get_stockpile_targets(f.owner, f.grain) == Approx(grain * 1095.0f));
		CHECK(world.market_get_army_demand(market, f.fuel) == 0.0f);
		CHECK(economy::combined_government_stockpile_demand(*f.state, market, f.fuel) == 0.0f);
		CHECK(world.nation_get_stockpile_targets(f.owner, f.fuel) == 0.0f);
		auto requirements = military::unit_get_last_required_goods_need<military::unit_consumption_type::supply>(*f.state, army);
		CHECK(requirements[f.grain] == Approx(grain));
		CHECK(requirements[f.fuel] == 0.0f);
		CHECK(world.regiment_get_supply_satisfaction(regiment) == Approx(satisfaction));
	};

	verify_consumers(0.10f, 0.5f);
	culture::apply_technology(*f.state, f.owner, exact);
	CHECK(research_basket(*f.state, f.owner, unit).empty());
	verify_consumers(0.0f, 1.0f);
	culture::remove_technology(*f.state, f.owner, exact);

	SECTION("Reduction applied first") {
		culture::apply_technology(*f.state, f.owner, deficit);
		CHECK(research_basket(*f.state, f.owner, unit).empty());
		verify_consumers(0.0f, 1.0f);
		culture::apply_invention(*f.state, f.owner, addition);
	}
	SECTION("Addition applied first") {
		culture::apply_invention(*f.state, f.owner, addition);
		verify_consumers(0.20f, 0.5f);
		culture::apply_technology(*f.state, f.owner, deficit);
	}
	verify_consumers(0.05f, 0.5f);
	for(int i = 0; i < 2; ++i) {
		military::rebuild_national_supply_costs(*f.state);
		verify_consumers(0.05f, 0.5f);
	}
	culture::remove_invention(*f.state, f.owner, addition);
	verify_consumers(0.0f, 1.0f);
	culture::remove_technology(*f.state, f.owner, deficit);
	verify_consumers(0.10f, 0.5f);
}

TEST_CASE("Supply satisfaction allocates research goods without shifting the build basket", "[research_supply]") {
	research_supply_fixture f;
	auto invention = f.motorization();
	f.initialize();
	culture::apply_invention(*f.state, f.owner, invention);
	auto& world = f.state->world;
	world.army_resize_unit_supply_commodity_float_buffer_2(world.unit_supply_commodity_size());
	world.army_resize_unit_build_commodity_float_buffer_2(world.unit_build_commodity_size());
	world.army_supply_route_resize_buffered_supply_goods(world.unit_supply_commodity_size());
	world.army_supply_route_resize_buffered_reinforcement_goods(world.unit_build_commodity_size());
	auto army = f.add_army(f.owner);
	auto a = f.add_regiment(army, f.infantry);
	auto b = f.add_regiment(army, f.guard);
	auto origin = world.create_market();
	auto route = world.force_create_army_supply_route(army, origin);
	auto path = world.force_create_supply_route_path(world.create_province(), origin);
	world.force_create_army_route_path(route, path);
	world.army_supply_route_set_is_active(route, true);
	world.supply_route_path_set_throughput(path, 1.0f);

	for(auto [good, required] : std::array{ std::pair{f.grain, 2.0f}, std::pair{f.cars, 0.1f}, std::pair{f.fuel, 0.2f} }) {
		auto supply_good = world.commodity_get_unit_supply_commodity(good);
		world.army_set_unit_supply_commodity_float_buffer_2(army, supply_good, required);
		world.army_supply_route_set_buffered_supply_goods(route, supply_good, required);
	}
	for(auto regiment : { a, b }) {
		world.regiment_set_last_required_supply_percent_base_cost(regiment, 1.0f);
		world.regiment_set_last_required_reinforcement_percent_base_cost(regiment, 0.5f);
	}
	auto requirements = military::unit_get_last_required_goods_need<military::unit_consumption_type::supply>(*f.state, army);
	CHECK(requirements[f.cars] == Approx(0.1f));
	CHECK(requirements[f.fuel] == Approx(0.2f));
	auto reinforcements = military::unit_get_last_required_goods_need<military::unit_consumption_type::reinforcement>(*f.state, army);
	CHECK(reinforcements[f.steel] == Approx(2.0f));
	CHECK(reinforcements[f.cars] == Approx(0.0f));

	logistics::update_unit_commodity_satisfaction(*f.state, army);
	CHECK(world.regiment_get_supply_satisfaction(a) == Approx(1.0f));
	CHECK(world.regiment_get_supply_satisfaction(b) == Approx(1.0f));
	world.army_supply_route_set_buffered_supply_goods(route, world.commodity_get_unit_supply_commodity(f.fuel), 0.05f);
	logistics::update_unit_commodity_satisfaction(*f.state, army);
	CHECK(world.regiment_get_supply_satisfaction(a) == Approx(1.075f / 1.15f));
	CHECK(world.regiment_get_supply_satisfaction(b) == Approx(1.075f / 1.15f));
}

TEST_CASE("Naval upkeep research changes fleet demand and supply without charging repairs", "[research_supply]") {
	research_supply_fixture f;
	auto technology = f.parse_tech("cruiser = { supply_cost = { fuel = 0.25 } } }");
	f.initialize();
	culture::apply_technology(*f.state, f.owner, technology);
	auto& world = f.state->world;
	world.nation_set_naval_supply_points(f.owner, 10);
	world.nation_set_naval_spending(f.owner, 100);
	world.nation_set_naval_supply_consumption(f.owner, 100);
	world.nation_resize_unit_supply_and_build_commodity_float_buffer_2(world.unit_supply_and_build_commodity_size());
	world.market_resize_price(world.commodity_size());
	world.market_resize_navy_demand(world.commodity_size());
	world.market_resize_government_stockpile_demand_weights(world.commodity_size());
	world.province_resize_building_level(economy::max_building_types);
	world.navy_resize_unit_supply_commodity_float_buffer_2(world.unit_supply_commodity_size());
	world.navy_resize_unit_build_commodity_float_buffer_2(world.unit_build_commodity_size());
	world.navy_supply_route_resize_buffered_supply_goods(world.unit_supply_commodity_size());
	world.navy_supply_route_resize_buffered_reinforcement_goods(world.unit_build_commodity_size());
	auto market = f.add_market(f.owner);
	auto port = world.create_province();
	auto navy = world.create_navy();
	world.navy_set_controller_from_navy_control(navy, f.owner);
	world.force_create_navy_location(navy, port);
	auto ship = world.create_ship();
	world.ship_set_type(ship, f.ship_type);
	world.ship_set_strength(ship, 1.0f);
	world.force_create_navy_membership(ship, navy);

	economy::populate_navy_consumption(*f.state);
	CHECK(world.market_get_navy_demand(market, f.fuel) == Approx(0.375f));
	CHECK(world.market_get_navy_demand(market, f.steel) == Approx(0.0f));

	auto route = world.force_create_navy_supply_route(navy, market);
	auto path = world.force_create_supply_route_path(port, market);
	world.force_create_navy_route_path(route, path);
	world.navy_supply_route_set_is_active(route, true);
	world.supply_route_path_set_throughput(path, 1.0f);
	auto fuel = world.commodity_get_unit_supply_commodity(f.fuel);
	world.navy_set_unit_supply_commodity_float_buffer_2(navy, fuel, 0.25f);
	world.navy_supply_route_set_buffered_supply_goods(route, fuel, 0.125f);
	world.ship_set_last_required_supply_percent_base_cost(ship, 1.0f);
	world.ship_set_last_required_reinforcement_percent_base_cost(ship, 0.5f);
	auto repairs = military::unit_get_last_required_goods_need<military::unit_consumption_type::reinforcement>(*f.state, navy);
	CHECK(repairs[f.steel] == Approx(1.5f));
	CHECK(repairs[f.fuel] == Approx(0.0f));
	auto steel = world.commodity_get_unit_build_commodity(f.steel);
	world.nation_set_naval_reinforcement_consumption(f.owner, 100);
	world.navy_set_unit_build_commodity_float_buffer_2(navy, steel, 1.5f);
	world.navy_supply_route_set_buffered_reinforcement_goods(route, steel, 1.5f);
	logistics::update_unit_commodity_satisfaction(*f.state, navy);
	CHECK(world.ship_get_supply_satisfaction(ship) == Approx(0.5f));
	CHECK(world.ship_get_reinforcement_satisfaction(ship) == Approx(1.0f));
	world.navy_supply_route_set_buffered_supply_goods(route, fuel, 0.25f);
	logistics::update_unit_commodity_satisfaction(*f.state, navy);
	CHECK(world.ship_get_supply_satisfaction(ship) == Approx(1.0f));
}

TEST_CASE("Scenario and save sections retain research definitions and active effects separately", "[research_supply]") {
	research_supply_fixture f;
	auto invention = f.motorization();
	auto tech = f.parse_tech("infantry = { supply_cost = { grain = 0.5 fuel = 0.25 } } cavalry = { supply_cost = { grain = -2 } } }");
	f.initialize();
	culture::apply_invention(*f.state, f.owner, invention);
	culture::apply_technology(*f.state, f.owner, tech);
	auto expected = research_basket(*f.state, f.owner, f.infantry);

	auto restored = std::make_unique<sys::state>();
	std::vector<uint8_t> scenario(sys::sizeof_scenario_section(*f.state).total_size);
	auto scenario_end = sys::write_scenario_section(scenario.data(), *f.state);
	REQUIRE(scenario_end == scenario.data() + scenario.size());
	REQUIRE(sys::read_scenario_section(scenario.data(), scenario_end, *restored) == scenario_end);
	auto checksum_offset = sys::sizeof_scenario_section(*f.state).checksum_offset;
	auto& amount = f.state->military_definitions.research_supply_costs.front().amount;
	auto original_amount = amount;
	amount += 0.125f;
	std::vector<uint8_t> altered_scenario(scenario.size());
	REQUIRE(sys::write_scenario_section(altered_scenario.data(), *f.state) == altered_scenario.data() + altered_scenario.size());
	CHECK_FALSE(std::equal(scenario.begin() + checksum_offset, scenario.end(), altered_scenario.begin() + checksum_offset));
	amount = original_amount;
	std::vector<uint8_t> save(sys::sizeof_save_section(*f.state));
	auto save_end = sys::write_save_section(save.data(), *f.state);
	REQUIRE(save_end == save.data() + save.size());
	REQUIRE(sys::read_save_section(save.data(), save_end, *restored) == save_end);
	CHECK(restored->military_definitions.national_supply_costs.empty());
	REQUIRE(restored->world.nation_get_active_technologies(f.owner, tech));
	REQUIRE(restored->world.nation_get_active_inventions(f.owner, invention));
	for(int attempt = 0; attempt < 2; ++attempt) {
		military::rebuild_national_supply_costs(*restored);
		CHECK(research_basket(*restored, f.owner, f.infantry) == expected);
		CHECK(research_basket(*restored, f.owner, f.cavalry).empty());
		CHECK(research_basket(*restored, f.other, f.cavalry).at(f.grain) == Approx(1.0f));
	}
	CHECK_FALSE(research_basket(*restored, f.other, f.infantry).contains(f.cars));

	std::vector<uint8_t> mp_state(sys::sizeof_entire_mp_state(*f.state));
	auto mp_end = sys::write_entire_mp_state(mp_state.data(), *f.state);
	REQUIRE(mp_end == mp_state.data() + mp_state.size());
	REQUIRE(sys::read_entire_mp_state(mp_state.data(), mp_end, *restored) == mp_end);
	military::rebuild_national_supply_costs(*restored);
	CHECK(research_basket(*restored, f.owner, f.infantry) == expected);
}

TEST_CASE("Research supply baskets can exceed the unit definition commodity capacity", "[research_supply]") {
	research_supply_fixture f;
	std::vector<dcon::commodity_id> extras;
	std::string input = "infantry = { supply_cost = { fuel = 0 ";
	for(size_t i = 0; i < economy::commodity_set::set_size + 2; ++i) {
		auto name = "extra_" + std::to_string(i);
		extras.push_back(f.add_good(name));
		input += name + " = 0.125 ";
	}
	auto tech = f.parse_tech(input + "} } }");
	f.initialize();
	CHECK_FALSE(f.state->world.commodity_get_unit_supply_commodity(f.fuel));
	culture::apply_technology(*f.state, f.owner, tech);
	auto basket = research_basket(*f.state, f.owner, f.infantry);
	REQUIRE(basket.size() == extras.size() + 1);
	for(auto good : extras) {
		CHECK(basket.at(good) == Approx(0.125f));
		CHECK(f.state->world.commodity_get_unit_supply_commodity(good));
	}
	f.parse_tech("infantry = { supply_cost = { nonexistent = 1 fuel = 1e9999 fuel = 281474976710656 } } }");
	CHECK(f.errors.accumulated_errors.find("nonexistent") != std::string::npos);
	CHECK(f.errors.accumulated_errors.find("fuel") != std::string::npos);
	CHECK_FALSE(f.state->world.commodity_get_unit_supply_commodity(f.fuel));
}
