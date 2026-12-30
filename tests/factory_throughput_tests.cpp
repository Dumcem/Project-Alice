#include "economy_production.hpp"

TEST_CASE("Factory throughput explanation follows production at zero, one and ten levels", "[factory_throughput]") {
	building_tests::sites site(1);
	auto& state = *site.state;
	auto& w = state.world;
	auto p = site.land[0];
	auto type = w.create_factory_type();
	auto f = w.create_factory();
	w.factory_type_set_base_workforce(type, 5000);
	w.factory_set_building_type(f, type);
	w.force_create_factory_location(f, p);
	w.province_resize_demographics(demographics::size(state));
	w.province_resize_advanced_province_building_max_private_size(advanced_province_buildings::list::total);
	w.factory_set_technology_scale(f, 1.5f);
	w.factory_set_triggered_modifiers(f, 0.25f);
	w.province_set_modifier_values(p, sys::provincial_mod_offsets::local_factory_throughput, 0.4f);

	for(int levels : {0, 1, 10}) {
		CAPTURE(levels);
		float size = 5000.f * levels;
		w.factory_set_size(f, size);
		auto details = economy::factory_operation::explain_throughput_multiplier(state, f);
		float actual = economy::factory_throughput_multiplier(state, f, site.owner, p, w.province_get_state_membership(p), size);
		float scale = 1.f + 0.01f * levels;
		// With no urban development the household factor is 0.75 * 0.5.
		float unit_scale = 1.5f * 1.4f * 1.25f * 0.375f;
		CHECK(details.from_scale == Approx(scale));
		CHECK(actual / unit_scale == Approx(details.from_scale));
		CHECK(details.total == Approx(unit_scale * scale));
		CHECK(details.total == Approx(actual));
	}
}

TEST_CASE("Specific throughput composes across research, grants and reload", "[goods_throughput]") {
	research_supply_fixture f;
	auto& state = *f.state;
	auto& w = state.world;
	auto parts = f.add_good("machine_parts");
	auto machining = f.parse_tech("year = 1956 cost = 58000 factory_goods_throughput = { machine_parts = 0.05 } }");
	auto alloys = f.parse_tech("factory_goods_throughput = { steel = 0.10 } }");
	auto extra = f.parse_tech("factory_goods_throughput = { machine_parts = 0.02 } }");
	auto inv = f.parse_invention("effect = { factory_goods_throughput = { machine_parts = 0.03 } } }");
	INFO(f.errors.accumulated_errors);
	f.initialize();
	REQUIRE(w.technology_get_modified_units(machining).size() == 0);
	REQUIRE(w.technology_get_modified_units(alloys).size() == 0);
	auto resize = [](sys::state& s) {
		auto& world = s.world;
		world.nation_resize_rgo_goods_output(world.commodity_size());
		world.nation_resize_factory_goods_output(world.commodity_size());
		world.nation_resize_factory_goods_throughput(world.commodity_size());
		world.nation_resize_rgo_size(world.commodity_size());
		world.nation_resize_unlocked_commodities(world.commodity_size());
		world.nation_resize_max_building_level(economy::max_building_types);
		world.nation_resize_modifier_values(sys::national_mod_offsets::count);
		world.nation_resize_active_unit(uint32_t(s.military_definitions.unit_base_definitions.size()));
		world.nation_resize_unit_stats(uint32_t(s.military_definitions.unit_base_definitions.size()));
	};
	resize(state);
	auto verify = [&](sys::state& s, float m, float steel) {
		for(auto good : {parts, f.steel, f.grain}) {
			float expected = good == parts ? m : (good == f.steel ? steel : 0.f);
			CHECK(s.world.nation_get_factory_goods_throughput(f.owner, good) == Approx(expected).margin(0.000001));
			CHECK(s.world.nation_get_factory_goods_output(f.owner, good) == 0.f);
			CHECK(s.world.nation_get_factory_goods_throughput(f.other, good) == 0.f);
			CHECK(economy::factory_investment_efficiency(s, f.owner, good, 1.f) == Approx((1.f + expected) / 2.f));
		}
	};
	verify(state, 0.f, 0.f);
	state.culture_definitions.tech_folders.emplace_back();
	state.defines.tech_year_span = 150.f;
	w.nation_set_owned_province_count(f.owner, 1);
	w.nation_set_current_research(f.owner, machining);
	w.nation_set_research_points(f.owner, 58000.f);
	culture::update_research(state, 1956);
	REQUIRE(w.nation_get_active_technologies(f.owner, machining));
	verify(state, 0.05f, 0.f);

	using slot = trigger::slot_contents;
	std::string script = "high_temperature_alloys = yes";
	parsers::token_generator gen(script.data(), script.data() + script.size());
	f.context.map_of_technologies.emplace("high_temperature_alloys", parsers::pending_tech_content{gen, alloys});
	parsers::effect_building_context ec(f.context, slot::nation, slot::nation, slot::empty);
	auto key = parsers::make_effect(gen, f.errors, ec);
	REQUIRE(f.errors.accumulated_errors.empty());
	auto n = trigger::to_generic(f.owner);
	for(int i = 0; i < 2; ++i)
		effect::execute(state, key, n, n, 0, 1, 2);
	verify(state, 0.05f, 0.10f);

	auto restored = std::make_unique<sys::state>();
	std::vector<uint8_t> scenario(sys::sizeof_scenario_section(state).total_size);
	auto end = sys::write_scenario_section(scenario.data(), state);
	REQUIRE(end == scenario.data() + scenario.size());
	REQUIRE(sys::read_scenario_section(scenario.data(), end, *restored) == end);
	std::vector<uint8_t> save(sys::sizeof_save_section(state));
	end = sys::write_save_section(save.data(), state);
	REQUIRE(end == save.data() + save.size());
	REQUIRE(sys::read_save_section(save.data(), end, *restored) == end);
	resize(*restored);
	for(int i = 0; i < 2; ++i) {
		culture::clear_existing_tech_effects(*restored);
		culture::repopulate_technology_effects(*restored);
		culture::repopulate_invention_effects(*restored);
		verify(*restored, 0.05f, 0.10f);
	}
	culture::apply_invention(state, f.owner, inv);
	culture::apply_technology(state, f.owner, extra);
	verify(state, 0.10f, 0.10f);
	culture::clear_existing_tech_effects(state);
	culture::repopulate_technology_effects(state);
	culture::repopulate_invention_effects(state);
	verify(state, 0.10f, 0.10f);
	culture::remove_invention(state, f.owner, inv);
	verify(state, 0.07f, 0.10f);
	culture::remove_technology(state, f.owner, extra);
	verify(state, 0.05f, 0.10f);

	auto p = w.create_province();
	w.province_set_nation_from_province_ownership(p, f.owner);
	w.province_resize_advanced_province_building_max_private_size(advanced_province_buildings::list::total);
	for(auto good : {parts, f.steel, f.grain}) {
		auto type = w.create_factory_type();
		w.factory_type_set_base_workforce(type, 5000);
		w.factory_type_set_output(type, good);
		auto before = w.factory_size();
		economy::add_factory_level_to_province(state, p, type);
		REQUIRE(w.factory_size() == before + 1);
		for(auto fac : w.province_get_factory_location(p)) {
			if(fac.get_factory().get_building_type() == type)
				CHECK(fac.get_factory().get_technology_scale() == Approx(good == parts ? 0.10f : good == f.steel ? 0.15f : 0.05f));
		}
	}
}

TEST_CASE("Technology throughput rejects unknown goods", "[goods_throughput]") {
	research_supply_fixture f;
	auto id = f.parse_tech("factory_goods_throughput = { missing_good = 0.10 } }");
	CHECK(f.errors.accumulated_errors.find("Invalid commodity missing_good") != std::string::npos);
	CHECK(f.state->world.technology_get_factory_goods_throughput(id).size() == 0);
}

TEST_CASE("Discarded specific input does not leak into commodity output or throughput", "[goods_throughput]") {
	research_supply_fixture f;
	auto inv = f.parse_invention("effect = { factory_goods_input = { steel = -0.05 } } }");
	REQUIRE(f.errors.accumulated_errors.empty());
	CHECK(f.state->world.invention_get_factory_goods_output(inv).size() == 0);
	CHECK(f.state->world.invention_get_factory_goods_throughput(inv).size() == 0);
}
