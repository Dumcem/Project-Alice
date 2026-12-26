namespace farm_tests {
using namespace economy;

struct farm : mine_tests::site {
	dcon::commodity_id second = state->world.create_commodity();
	dcon::commodity_id mine = state->world.create_commodity();
	farm() {
		auto& w = state->world;
		w.province_resize_rgo_potential(3);
		w.province_resize_rgo_size(3);
		w.province_resize_rgo_land(3);
		w.province_resize_rgo_max_size(3);
		w.province_resize_rgo_target_employment(3);
		w.province_resize_rgo_efficiency(3);
		w.province_resize_rgo_base_efficiency(3);
		w.province_resize_rgo_max_efficiency(3);
		w.market_resize_price(3);
		w.nation_resize_production_directive(production_directives::size(*state));
		w.state_instance_resize_production_directive(production_directives::size(*state));
		w.nation_resize_rgo_size(3);
		w.commodity_set_is_mine(mine, true);
		w.province_set_rgo_base_size(p, 100.f);
		for(auto good : {c, second}) {
			w.commodity_set_is_mine(good, false);
			w.commodity_set_rgo_amount(good, 1.f);
			w.province_set_rgo_size(p, good, 0.f);
			w.province_set_rgo_target_employment(p, good, 0.f);
			w.province_set_rgo_potential(p, good, 100.f);
			w.province_set_rgo_base_efficiency(p, good, 1.f);
		}
		w.nation_set_private_investment(owner, 8080.f);
	}
	void price(dcon::commodity_id good, float value) {
		auto& w = state->world;
		w.market_set_price(w.state_instance_get_market_from_local_market(w.province_get_state_membership(p)), good, value);
	}
	float area(dcon::commodity_id good) { return state->world.province_get_rgo_land(p, good); }
	float jobs(dcon::commodity_id good) { return state->world.province_get_rgo_size(p, good); }
	void run() { update_production_investement_consumption(*state); }
};

TEST_CASE("Two simultaneous orders share commercial land independently of iteration order", "[farm_growth]") {
	auto reverse = GENERATE(false, true);
	auto bonus = GENERATE(0.f, 0.30f, 0.75f);
	farm f;
	auto& w = f.state->world;
	auto grain = reverse ? f.second : f.c;
	auto cotton = reverse ? f.c : f.second;
	f.price(grain, 120.f);
	f.price(cotton, 80.f);
	w.province_set_capitalists_share(f.p, 0.3f);
	w.nation_set_rgo_size(f.owner, grain, bonus);
	CHECK(f.jobs(grain) == 0.f);
	CHECK(f.area(grain) == 0.f);
	CHECK(w.province_get_rgo_target_employment(f.p, grain) == 0.f);
	CHECK(w.province_get_rgo_base_efficiency(f.p, grain) == 1.f);
	f.run();
	// 07.05: orders of 120 and 80 before the individual cap, with 100 free units.
	auto x = std::min(120.f, 100.f * (1.f + bonus));
	auto factor = 100.f / (x / (1.f + bonus) + 80.f);
	CHECK(std::abs(f.jobs(grain) - 0.8f * factor * x) < 0.001f);
	CHECK(std::abs(f.jobs(cotton) - 0.8f * factor * 80.f) < 0.001f);
	CHECK(std::abs(f.area(grain) + f.area(cotton) - 80.f) < 0.001f);
	CHECK(std::abs(f.area(grain) * (1.f + bonus) - f.jobs(grain)) < 0.001f);
	CHECK(std::abs(subsistence_max_pseudoemployment(*f.state, f.p) - 77.f) < 0.001f);
	auto demand = w.province_get_labor_demand(f.p, labor::basic_education);
	CHECK(std::abs(demand - factor * (x + 80.f) * 20.f) < 0.01f);
	CHECK(std::abs(8080.f - w.nation_get_private_investment(f.owner) - demand * 0.8f) < 0.01f);
}

TEST_CASE("Farm limits, invalid orders and mining coexistence", "[farm_growth]") {
	farm f;
	auto& w = f.state->world;
	w.province_set_rgo_potential(f.p, f.second, 0.f);
	w.province_set_rgo_potential(f.p, f.c, 20.f);
	w.province_set_labor_actual_probability_to_buy(f.p, labor::basic_education, 1.f);
	float density = 1.f;
	bool no_fill = false;
	bool no_labor = false;
	bool mixed = false;
	SECTION("specific") { w.nation_set_rgo_size(f.owner, f.c, 0.75f); density = 1.75f; }
	SECTION("national") { w.nation_set_modifier_values(f.owner, sys::national_mod_offsets::farm_rgo_size, 0.5f); density = 1.5f; }
	SECTION("province") { w.province_set_modifier_values(f.p, sys::provincial_mod_offsets::farm_rgo_size, 0.5f); density = 1.5f; }
	SECTION("cumulative") {
		w.nation_set_rgo_size(f.owner, f.c, 0.75f);
		w.nation_set_modifier_values(f.owner, sys::national_mod_offsets::farm_rgo_size, 0.25f);
		w.province_set_modifier_values(f.p, sys::provincial_mod_offsets::farm_rgo_size, 0.5f);
		density = 2.5f;
	}
	SECTION("zero negative tiny or invalid multiplier") {
		float local = GENERATE(-1.f, -10.f, -0.999999f, std::numeric_limits<float>::infinity());
		w.province_set_modifier_values(f.p, sys::provincial_mod_offsets::farm_rgo_size, local);
		no_fill = true;
	}
	SECTION("no capital") { w.nation_set_private_investment(f.owner, 0.f); no_fill = true; }
	SECTION("no labor") {
		w.province_set_labor_actual_probability_to_buy(f.p, labor::basic_education, 0.f);
		no_fill = no_labor = true;
	}
	SECTION("invalid wage") {
		auto wage = GENERATE(0.f, -1.f, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN());
		w.province_set_labor_price(f.p, labor::basic_education, wage);
		no_fill = true;
	}
	SECTION("mines do not compete for land") {
		w.commodity_set_rgo_amount(f.mine, 1.f);
		w.province_set_rgo_potential(f.p, f.mine, 50.f);
		mixed = true;
	}
	auto capital = w.nation_get_private_investment(f.owner);
	f.run();
	CHECK(f.area(f.second) == 0.f);
	CHECK(f.jobs(f.second) == 0.f);
	CHECK(f.area(f.mine) == 0.f);
	CHECK(f.jobs(f.mine) == (mixed ? 50.f : 0.f));
	CHECK(f.area(f.c) == (no_fill ? 0.f : 20.f));
	CHECK(f.jobs(f.c) == (no_fill ? 0.f : 20.f * density));
	CHECK(capital - w.nation_get_private_investment(f.owner) == 20.f * (f.jobs(f.c) + f.jobs(f.mine)));
	CHECK(w.province_get_labor_demand(f.p, labor::basic_education) == (no_labor ? 400.f : 20.f * (f.jobs(f.c) + f.jobs(f.mine))));
}

TEST_CASE("Historical land survives transfer, loss of a bonus and repeated reload", "[farm_growth]") {
	farm f;
	auto& w = f.state->world;
	w.province_set_rgo_size(f.p, f.c, 40.f);
	seed_farm_land(*f.state, f.p);
	CHECK(f.area(f.c) == 40.f);
	w.nation_set_rgo_size(f.owner, f.c, 0.75f);
	w.province_set_rgo_target_employment(f.p, f.c, 40.f);
	w.province_set_rgo_potential(f.p, f.second, 0.f);
	f.run();
	float developed = f.jobs(f.c);
	float used = f.area(f.c);
	CHECK(developed > used);
	w.nation_set_rgo_size(f.owner, f.c, 0.f);
	w.province_set_nation_from_province_ownership(f.p, f.other);
	w.province_set_rgo_base_size(f.p, 10.f);
	w.nation_set_private_investment(f.other, 10000.f);
	CHECK(f.area(f.c) == used);
	CHECK(f.jobs(f.c) == developed);
	f.run();
	CHECK(f.area(f.c) == used * 0.9999f);
	CHECK(f.jobs(f.c) == developed * 0.9999f);
	CHECK(w.nation_get_private_investment(f.other) == 10000.f);
	for(int i = 0; i < 2; ++i) {
		f.reload();
		CHECK(f.area(f.c) == used * 0.9999f);
		CHECK(f.jobs(f.c) == developed * 0.9999f);
		CHECK(available_farm_land(*f.state, f.p, false) == 0.f);
	}
}

TEST_CASE("Changing a crop grants only unoccupied historical land", "[farm_growth]") {
	farm f;
	auto& w = f.state->world;
	auto workers = w.create_pop_type();
	w.pop_type_set_is_paid_rgo_worker(workers, true);
	w.province_resize_demographics(demographics::size(*f.state));
	w.province_set_demographics(f.p, demographics::to_key(*f.state, workers), 100.f);
	w.province_set_rgo(f.p, f.c);
	w.province_set_rgo_size(f.p, f.c, 130.f);
	w.province_set_rgo_land(f.p, f.c, 90.f);
	w.province_set_rgo_potential(f.p, f.second, 0.f);
	province::set_rgo(*f.state, f.p, f.second);
	CHECK(f.jobs(f.c) == 130.f);
	CHECK(f.area(f.c) == 90.f);
	CHECK(f.jobs(f.second) == 10.f);
	CHECK(f.area(f.second) == 10.f);
	CHECK(w.province_get_rgo_target_employment(f.p, f.second) == 10.f);
	CHECK(w.province_get_rgo_potential(f.p, f.second) == 100.f);
	province::set_rgo(*f.state, f.p, f.c);
	CHECK(f.jobs(f.c) == 130.f);
	CHECK(f.area(f.c) + f.area(f.second) == 100.f);
}
} // namespace farm_tests
