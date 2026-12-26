#include "economy_production.hpp"
#include "mine_investment.hpp"

namespace mine_tests {
using namespace economy;

struct site : building_tests::sites {
	dcon::province_id p = land[0];
	dcon::commodity_id c = state->world.create_commodity();
	site() : sites(1) {
		auto& w = state->world;
		for(size_t i = 1; i < land.size(); ++i)
			w.province_set_nation_from_province_ownership(land[i], {});
		w.commodity_set_is_mine(c, true);
		w.commodity_set_rgo_amount(c, 1.f);
		w.province_resize_rgo_potential(1);
		w.province_resize_rgo_size(1);
		w.province_resize_rgo_land(1);
		w.province_resize_rgo_target_employment(1);
		w.province_resize_rgo_efficiency(1);
		w.province_resize_rgo_base_efficiency(1);
		w.province_resize_rgo_max_efficiency(1);
		w.province_resize_labor_price(labor::total);
		w.province_resize_labor_actual_probability_to_buy(labor::total);
		w.province_resize_labor_demand(labor::total);
		w.market_resize_price(1);
		w.nation_resize_production_directive(production_directives::size(*state));
		w.state_instance_resize_production_directive(production_directives::size(*state));
		w.nation_resize_rgo_size(1);
		w.province_set_rgo_potential(p, c, 100000.f);
		w.province_set_rgo_size(p, c, 100000.f);
		w.province_set_rgo_target_employment(p, c, 100000.f);
		w.province_set_rgo_base_size(p, 100000.f);
		w.province_set_labor_price(p, labor::basic_education, 1.f);
		w.province_set_labor_actual_probability_to_buy(p, labor::basic_education, 0.8f);
		w.nation_set_private_investment(owner, 42000.f);
	}
	float limit() {
		return mine_development_limit(*state, state->world.province_get_nation_from_province_ownership(p), p, c);
	}
};

TEST_CASE("Mining orders cap requested work before labor rationing", "[mine_growth]") {
	// Old M=1: at S=G and X=20040 order 500, charge 16000, retain only 10.
	auto order = plan_mine_expansion(100000.f, 100000.f, 20040.f, 1.f, 0.8f);
	CHECK(order.demand == 400.f);
	CHECK(order.spent == 320.f);
	CHECK(order.size == 99998.f);
	auto scarce = plan_mine_expansion(100000.f, 275000.f, 20040.f, 1.f, 0.f);
	CHECK(scarce.demand == 20000.f);
	CHECK(scarce.spent == 0.f);
	CHECK(scarce.size == 99990.f);
	auto inf = std::numeric_limits<float>::infinity();
	for(auto bad : {0.f, -1.f, inf, std::numeric_limits<float>::quiet_NaN()}) {
		CHECK(plan_mine_expansion(100000.f, 275000.f, 20040.f, bad, 1.f).demand == 0.f);
		CHECK(plan_mine_expansion(100000.f, 275000.f, bad, 1.f, 1.f).spent == 0.f);
		CHECK(plan_mine_expansion(100000.f, bad, 20040.f, 1.f, 1.f).size == 99990.f);
	}
	CHECK(plan_mine_expansion(100000.f, 275000.f, 20040.f, 1.f, inf).demand == 0.f);
}

TEST_CASE("Mining uses the owner and aggregate provincial modifiers exactly once", "[mine_growth]") {
	site f;
	auto& w = f.state->world;
	auto n = sys::national_mod_offsets::mine_rgo_size;
	auto p = sys::provincial_mod_offsets::mine_rgo_size;
	CHECK(f.limit() == 100000.f);
	w.nation_set_modifier_values(f.owner, n, 0.25f);
	CHECK(f.limit() == 125000.f);
	w.nation_set_modifier_values(f.owner, n, 0.f);
	w.province_set_modifier_values(f.p, p, 0.5f);
	CHECK(f.limit() == 150000.f);
	w.nation_set_modifier_values(f.owner, n, 0.25f);
	w.nation_set_rgo_size(f.owner, f.c, 1.75f);
	CHECK(f.limit() == 350000.f);
	w.province_set_modifier_values(f.p, p, -10.f);
	CHECK(f.limit() == 0.f);
	CHECK(total_nation_investments_tokens(*f.state, f.owner) > 0.f);
	update_production_investement_consumption(*f.state);
	CHECK(w.province_get_rgo_size(f.p, f.c) == 99990.f);
	CHECK(w.province_get_labor_demand(f.p, labor::basic_education) == 0.f);
	CHECK(w.nation_get_private_investment(f.owner) == 42000.f);
	w.province_set_modifier_values(f.p, p, 0.f);
	w.province_set_nation_from_province_ownership(f.p, f.other);
	CHECK(f.limit() == 100000.f);
	w.province_set_nation_from_province_ownership(f.p, {});
	CHECK(f.limit() == 0.f);
	update_production_investement_consumption(*f.state);
	CHECK(w.province_get_rgo_size(f.p, f.c) == 99990.f);
	w.province_set_nation_from_province_ownership(f.p, f.owner);
	w.province_set_rgo_potential(f.p, f.c, 0.f);
	CHECK(f.limit() == 0.f);
	w.province_set_rgo_size(f.p, f.c, 0.f);
	CHECK(total_nation_investments_tokens(*f.state, f.owner) == 0.f);
}

TEST_CASE("An inherited mine can finance efficiency without extending the site", "[mine_growth]") {
	site f;
	auto& w = f.state->world;
	auto m = w.state_instance_get_market_from_local_market(w.province_get_state_membership(f.p));
	w.market_resize_demand(1);
	w.market_resize_actual_probability_to_buy(1);
	w.market_set_price(m, f.c, 10.f);
	w.market_set_actual_probability_to_buy(m, f.c, 1.f);
	auto& inputs = w.commodity_get_rgo_efficiency_inputs(f.c);
	inputs.commodity_type[0] = f.c;
	inputs.commodity_amounts[0] = 1.f;
	w.province_set_rgo_efficiency(f.p, f.c, 1.f);
	w.province_set_rgo_max_efficiency(f.p, f.c, 2.f);
	w.province_set_rgo_size(f.p, f.c, 160000.f);
	w.province_set_nation_from_province_ownership(f.p, f.other);
	w.nation_set_private_investment(f.other, 100.f);
	update_production_investement_consumption(*f.state);
	CHECK(w.province_get_rgo_size(f.p, f.c) == 159984.f);
	CHECK(w.province_get_labor_demand(f.p, labor::basic_education) == 0.f);
	CHECK(w.province_get_rgo_efficiency(f.p, f.c) > 1.f);
	CHECK(std::abs(w.market_get_demand(m, f.c) - 0.16f) < 0.00001f);
	CHECK(std::abs(w.nation_get_private_investment(f.other) - 98.4f) < 0.0001f);
}

TEST_CASE("Private investment distinguishes extraction from farms", "[mine_growth]") {
	site f;
	auto& w = f.state->world;
	float expected = 99997.52f;
	SECTION("neutral") {}
	SECTION("intermediate") {
		w.nation_set_rgo_size(f.owner, f.c, 0.25f);
		expected = 100129.2f;
	}
	SECTION("full") {
		w.nation_set_rgo_size(f.owner, f.c, 1.75f);
		expected = 100315.87f;
	}
	SECTION("farm uses the agricultural floor despite the specific bonus") {
		expected = 99990.f;
		w.province_set_rgo_land(f.p, f.c, 100000.f);
		w.commodity_set_is_mine(f.c, false);
		w.nation_set_rgo_size(f.owner, f.c, 1.75f);
		w.province_set_modifier_values(f.p, sys::provincial_mod_offsets::farm_rgo_size, -10.f);
	}
	SECTION("no funds") {
		w.nation_set_private_investment(f.owner, 0.f);
		expected = 99990.f;
	}
	auto capital = w.nation_get_private_investment(f.owner);
	CHECK(rgo_max_employment(*f.state, f.c, f.p) == 100000.f);
	update_production_investement_consumption(*f.state);
	CHECK(std::abs(w.province_get_rgo_size(f.p, f.c) - expected) < 0.02f);
	CHECK(w.province_get_rgo_target_employment(f.p, f.c) == 100000.f);
	CHECK(std::abs(capital - w.nation_get_private_investment(f.owner)
		- w.province_get_labor_demand(f.p, labor::basic_education) * 0.8f) < 0.01f);
}

TEST_CASE("Mine geography and developed capacity survive effect reconstruction", "[mine_growth]") {
	site f;
	f.state->world.technology_resize_increase_building(max_building_types);
	auto tech = f.state->world.create_technology();
	f.state->world.technology_get_rgo_size(tech).push_back(sys::commodity_modifier{1.75f, f.c});
	f.state->world.nation_resize_active_technologies(1);
	f.state->world.nation_set_active_technologies(f.owner, tech, true);
	f.state->world.province_set_rgo_size(f.p, f.c, 160000.f);
	f.reload();
	auto& w = f.state->world;
	w.nation_resize_rgo_size(1);
	w.nation_resize_unlocked_commodities(1);
	w.nation_resize_rgo_goods_output(1);
	w.nation_resize_factory_goods_output(1);
	w.nation_resize_factory_goods_throughput(1);
	CHECK(w.nation_get_active_technologies(f.owner, tech));
	for(bool active : {true, true, false}) {
		w.nation_set_active_technologies(f.owner, tech, active);
		culture::clear_existing_tech_effects(*f.state);
		culture::repopulate_technology_effects(*f.state);
		CHECK(f.limit() == (active ? 275000.f : 100000.f));
		CHECK(w.province_get_rgo_size(f.p, f.c) == 160000.f);
		CHECK(w.province_get_rgo_potential(f.p, f.c) == 100000.f);
	}
}
} // namespace mine_tests
