#include "ai_campaign.hpp"
#include "calendar_safety.hpp"
#include "demographics.hpp"
#include "nations.hpp"

// Reuse the unit and nation arrays needed by apply_technology.
TEST_CASE("Paid research, dual reserves and conditional completion dates", "[research_cost]") {
	research_supply_fixture f;
	auto& state = *f.state;
	auto& world = state.world;
	auto n = f.owner;
	auto tech = f.parse_tech("year = 1836 cost = 1500 }");
	f.initialize();
	state.culture_definitions.tech_folders.emplace_back();
	state.defines.tech_year_span = 150.f;
	state.start_date = sys::absolute_time_point({1836, 1, 1});
	state.end_date = sys::absolute_time_point({9999, 1, 1});
	state.current_date = sys::date{0};
	world.nation_set_is_civilized(n, true);
	world.nation_set_owned_province_count(n, 1);
	auto officers = world.create_pop_type();
	state.culture_definitions.officers = officers;
	world.pop_type_set_research_optimum(officers, 0.01f);
	world.nation_resize_demographics(demographics::size(state));
	world.nation_set_demographics(n, demographics::total, 1000.f);
	world.technology_set_leadership_cost(tech, 150);
	auto rp = [&](int year) { return culture::effective_technology_rp_cost(state, year, n, tech); };
	auto lp = [&](int year) { return culture::effective_technology_lp_cost(state, year, n, tech); };
	auto forecast = [&] { return nations::get_research_end_date(state, tech, n); };
	using timing = nations::research_timing;

	SECTION("Normal costs, subject and category discounts, last year and floor") {
		CHECK(rp(1836) == 1500.f);
		CHECK(rp(1911) == 750.f);
		CHECK(lp(1911) == 75.f);
		CHECK(rp(1985) == Approx(10.f).margin(0.001));
		for(auto year : {1986, 1987, 2015}) {
			CHECK(rp(year) == 1.f);
			CHECK(lp(year) == 1.f);
		}
		world.force_create_overlord(n, f.other);
		world.nation_set_active_technologies(f.other, tech, true);
		state.defines.tech_factor_vassal = 0.5f;
		world.nation_set_modifier_values(n, sys::national_mod_offsets::army_tech_research_bonus, 0.5f);
		CHECK(rp(1911) == Approx(250.f));
		CHECK(lp(1911) == Approx(25.f));
		CHECK(rp(1987) == 1.f);
		state.defines.tech_year_span = 0.f;
		CHECK(rp(1911) == Approx(500.f));
		world.nation_set_modifier_values(n, sys::national_mod_offsets::army_tech_research_bonus, -1.f);
		CHECK(rp(1911) == 750.f);
	}

	SECTION("Research checks both balances again and cannot credit a negative cost") {
		world.nation_set_current_research(n, tech);
		world.nation_set_research_points(n, 2.f);
		world.nation_set_leadership_points(n, 2.f);
		culture::update_research(state, 1985);
		CHECK(world.nation_get_current_research(n) == tech);
		culture::update_research(state, 1987);
		CHECK(world.nation_get_active_technologies(n, tech));
		CHECK(world.nation_get_research_points(n) == 1.f);
		CHECK(world.nation_get_leadership_points(n) == 1.f);
	}

	SECTION("Free technologies and fully banked costs") {
		world.nation_set_research_points(n, 1600.f);
		world.nation_set_leadership_points(n, 150.f);
		CHECK(forecast().timing == timing::next_tick);
		world.technology_set_cost(tech, 0);
		world.technology_set_leadership_cost(tech, 0);
		CHECK(rp(1987) == 0.f);
		CHECK(lp(1987) == 0.f);
		world.nation_set_current_research(n, tech);
		culture::update_research(state, 1987);
		CHECK(world.nation_get_active_technologies(n, tech));
		CHECK(world.nation_get_research_points(n) == 1600.f);
		CHECK(world.nation_get_leadership_points(n) == 150.f);
	}

	SECTION("The third's leadership is available on the fourth, including month changes") {
		world.technology_set_cost(tech, 0);
		world.nation_set_research_points(n, 900.f);
		CHECK(forecast().timing == timing::unknown);
		world.nation_set_leadership_points(n, 147.f);
		const auto repriced = sys::date({1839, 1, 1}, state.start_date);
		CHECK(forecast().date == repriced);
		world.nation_set_modifier_values(n, sys::national_mod_offsets::leadership, 3.f);
		CHECK(forecast().date == sys::date{3});
		state.current_date = sys::date{2};
		CHECK(forecast().date == sys::date{34});
		world.technology_set_cost(tech, 1000);
		world.nation_set_modifier_values(n, sys::national_mod_offsets::research_points, 1.f);
		CHECK(forecast().date == sys::date{102});
		CHECK(forecast().timing == timing::estimated);
	}

	SECTION("Repricing, insufficient income and the physical boundary") {
		world.technology_set_leadership_cost(tech, 0);
		state.defines.tech_year_span = 2.f;
		world.nation_set_research_points(n, 750.f);
		CHECK(forecast().date == sys::date{366});
		world.nation_set_research_points(n, 0.f);
		CHECK(forecast().timing == timing::unknown);
		world.nation_set_modifier_values(n, sys::national_mod_offsets::research_points, 1.e-25f);
		CHECK(forecast().timing == timing::beyond_calendar);
		CHECK_FALSE(bool(forecast().date));
		state.current_date = sys::date{65533};
		world.nation_set_modifier_values(n, sys::national_mod_offsets::research_points, 1.f);
		CHECK(forecast().date == sys::last_calendar_date);
		state.current_date = sys::last_calendar_date;
		CHECK(forecast().timing == timing::beyond_calendar);
		CHECK_FALSE(bool(forecast().date));
	}

	SECTION("Ordinary end, invalid reserves and a different calendar origin") {
		state.start_date = sys::absolute_time_point({1900, 1, 1});
		state.end_date = sys::absolute_time_point({1900, 1, 3});
		world.technology_set_leadership_cost(tech, 0);
		world.technology_set_year(tech, 1900);
		world.nation_set_modifier_values(n, sys::national_mod_offsets::research_points, 750.f);
		CHECK(forecast().timing == timing::unknown);
		state.end_date = sys::absolute_time_point({1900, 1, 4});
		CHECK(forecast().date == sys::date{2});
		world.nation_set_research_points(n, std::numeric_limits<float>::infinity());
		CHECK(forecast().timing == timing::unknown);
	}

	SECTION("AI checks leadership affordability deterministically") {
		state.current_date = sys::date({1987, 1, 1}, state.start_date);
		ai::update_ai_research(state);
		CHECK_FALSE(bool(world.nation_get_current_research(n)));
		world.nation_set_leadership_points(n, 1.f);
		for(int trial = 0; trial < 2; ++trial) {
			ai::update_ai_research(state);
			CHECK(world.nation_get_current_research(n) == tech);
			world.nation_set_current_research(n, {});
		}
	}
}
