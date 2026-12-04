
#include "catch2/catch.hpp"
#include "ai.hpp"
#include "commands.hpp"
#include "military_templates.hpp"
#include "parsers_declarations.hpp"
#include "serialization.hpp"

namespace {
struct historical_oob_fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	parsers::scenario_building_context context{*state};
	parsers::error_handler errors{"historical_oob.txt"};
	dcon::nation_id nation = state->world.create_nation();
	dcon::nation_id foreign = state->world.create_nation();
	dcon::unit_type_id infantry;

	historical_oob_fixture() {
		auto& world = state->world;
		state->culture_definitions.soldiers = world.create_pop_type();
		state->defines.pop_size_per_regiment = 2000.0f;
		state->defines.pop_min_size_for_regiment = 1000.0f;
		state->defines.soldier_to_pop_damage = 0.2f;
		state->defines.alice_full_reinforce = 1.0f;
		world.nation_resize_modifier_values(sys::national_mod_offsets::count);
		world.nation_set_modifier_values(nation, sys::national_mod_offsets::max_war_exhaustion, 1.0f);
		auto& units = state->military_definitions.unit_base_definitions;
		units.resize(2);
		infantry = units.emplace_back(military::unit_definition{});
		context.map_of_unit_types.emplace("infantry", infantry);
		context.original_id_to_prov_id_map.resize(32);
	}

	dcon::province_id province(int original_id, dcon::nation_id owner) {
		auto& world = state->world;
		const auto id = world.create_province();
		context.original_id_to_prov_id_map[original_id] = id;
		world.force_create_province_ownership(id, owner);
		world.force_create_province_control(id, owner);
		world.province_set_is_owner_core(id, true);
		return id;
	}

	dcon::pop_id soldiers(dcon::province_id province, float size) {
		auto& world = state->world;
		const auto pop = world.create_pop();
		world.force_create_pop_location(pop, province);
		world.pop_set_poptype(pop, state->culture_definitions.soldiers);
		world.pop_set_size(pop, size);
		return pop;
	}

	void parse(dcon::nation_id controller, std::string_view script, std::string_view file = "historical_oob.txt") {
		errors.file_name = file;
		parsers::token_generator tokens{script.data(), script.data() + script.size()};
		parsers::oob_file_context oob{context, controller};
		parsers::parse_oob_file(tokens, errors, oob);
	}

	void finalize() {
		parsers::finalize_oob_regiments(errors, context);
	}

	dcon::regiment_id named(std::string_view name) {
		dcon::regiment_id result;
		state->world.for_each_regiment([&](auto regiment) {
			if(state->to_string_view(state->world.regiment_get_name(regiment)) == name)
				result = regiment;
		});
		return result;
	}

	size_t linked(dcon::pop_id pop) {
		const auto links = state->world.pop_get_regiment_source(pop);
		return size_t(links.end() - links.begin());
	}

	std::unique_ptr<sys::state> round_trip() {
		auto restored = std::make_unique<sys::state>();
		std::vector<uint8_t> scenario(sys::sizeof_scenario_section(*state).total_size);
		const auto scenario_end = sys::write_scenario_section(scenario.data(), *state);
		REQUIRE(scenario_end == scenario.data() + scenario.size());
		REQUIRE(sys::read_scenario_section(scenario.data(), scenario_end, *restored) == scenario_end);
		std::vector<uint8_t> save(sys::sizeof_save_section(*state));
		const auto save_end = sys::write_save_section(save.data(), *state);
		REQUIRE(save_end == save.data() + save.size());
		REQUIRE(sys::read_save_section(save.data(), save_end, *restored) == save_end);
		return restored;
	}
};
}

TEST_CASE_METHOD(historical_oob_fixture, "OOB finalization preserves ordinary links and allows repeated exceptions on the same POP", "[historical_oob]") {
	auto& world = state->world;
	const auto local = province(1, nation);
	const auto camp = province(2, nation);
	const auto small = soldiers(local, 50.0f);
	const auto regular = soldiers(camp, 1000.0f);
	parse(nation, R"(
		army = { name = "Early army" location = 2
			regiment = { name = "Ordinary" type = infantry home = 2 }
			regiment = { name = "Small" type = infantry home = 1 }
			regiment = { name = "Above" type = infantry home = 2 }
			regiment = { name = "Small second" type = infantry home = 1 }
			regiment = { name = "Above second" type = infantry home = 2 }
		}
	)");
	const auto ordinary = named("Ordinary");
	const auto recovered = named("Small");
	const auto above = named("Above");
	REQUIRE(bool(ordinary));
	REQUIRE(bool(recovered));
	REQUIRE(bool(above));
	CHECK(world.regiment_get_pop_from_regiment_source(ordinary) == regular);
	CHECK_FALSE(bool(world.regiment_get_pop_from_regiment_source(recovered)));
	CHECK(errors.accumulated_warnings.empty());
	finalize();

	CHECK(world.regiment_get_pop_from_regiment_source(ordinary) == regular);
	CHECK(world.regiment_get_pop_from_regiment_source(recovered) == small);
	CHECK(world.regiment_get_pop_from_regiment_source(above) == regular);
	CHECK(linked(small) == 2u);
	CHECK(linked(regular) == 3u);
	CHECK(world.regiment_get_pop_from_regiment_source(named("Small second")) == small);
	CHECK(world.regiment_get_pop_from_regiment_source(named("Above second")) == regular);
	const auto army = world.regiment_get_army_from_army_membership(recovered);
	CHECK(world.regiment_get_army_from_army_membership(ordinary) == army);
	CHECK(world.regiment_get_type(recovered) == infantry);
	CHECK(world.regiment_get_strength(recovered) == 1.0f);
	CHECK(world.army_get_controller_from_army_control(army) == nation);
	CHECK(world.army_get_location_from_army_location(army) == camp);
	CHECK(state->to_string_view(world.army_get_name(army)) == "Early army");
	CHECK(errors.accumulated_warnings.find("assigned below the soldier POP threshold") != std::string::npos);
	CHECK(errors.accumulated_warnings.find("assigned above soldier POP capacity") != std::string::npos);
	CHECK(errors.accumulated_warnings.find("No fitting soldier pop") == std::string::npos);

	CHECK_FALSE(bool(military::find_available_soldier(*state, local, dcon::culture_id{})));
	CHECK_FALSE(bool(military::find_available_soldier(*state, camp, dcon::culture_id{})));
	world.pop_set_size(small, 1000.0f);
	CHECK_FALSE(bool(military::find_available_soldier(*state, local, dcon::culture_id{})));
	world.pop_set_size(small, 4000.0f);
	CHECK(military::find_available_soldier(*state, local, dcon::culture_id{}) == small);
	world.pop_set_size(small, 999.0f);
	CHECK_FALSE(bool(military::find_available_soldier(*state, local, dcon::culture_id{})));
	world.pop_set_size(small, 4000.0f);
	world.pop_set_poptype(small, world.create_pop_type());
	CHECK_FALSE(bool(military::find_available_soldier(*state, local, dcon::culture_id{})));
	CHECK(world.regiment_get_pop_from_regiment_source(recovered) == small);
}

TEST_CASE_METHOD(historical_oob_fixture, "OOB fallback uses load, POP size, province order and POP ID", "[historical_oob]") {
	auto& world = state->world;
	const auto owned_first = province(2, nation);
	const auto owned_second = province(1, nation);
	const auto unowned = province(3, {});
	const auto abroad = province(4, foreign);
	const auto tied_first = soldiers(owned_first, 500.0f);
	const auto tied_second = soldiers(owned_first, 500.0f);
	const auto other_province = soldiers(owned_second, 500.0f);
	const auto largest = soldiers(owned_second, 900.0f);
	const auto full = soldiers(owned_second, 2000.0f);
	soldiers(unowned, 10000.0f);
	soldiers(abroad, 10000.0f);
	// Change the inverse order. The tie within one province still uses the lower POP ID.
	world.pop_set_province_from_pop_location(tied_first, owned_second);
	world.pop_set_province_from_pop_location(tied_first, owned_first);
	parse(nation, R"(
		army = { location = 1
			regiment = { name = "Occupant one" type = infantry home = 1 }
			regiment = { name = "Occupant two" type = infantry home = 1 }
			regiment = { name = "First fallback" type = infantry home = 4 }
			regiment = { name = "Second fallback" type = infantry home = 3 }
			regiment = { name = "Third fallback" type = infantry home = 4 }
			regiment = { name = "Fourth fallback" type = infantry home = 4 }
			regiment = { name = "Fifth fallback" type = infantry home = 4 }
		}
	)");
	finalize();

	CHECK(world.regiment_get_pop_from_regiment_source(named("First fallback")) == largest);
	CHECK(world.regiment_get_pop_from_regiment_source(named("Second fallback")) == tied_first);
	CHECK(world.regiment_get_pop_from_regiment_source(named("Third fallback")) == tied_second);
	CHECK(world.regiment_get_pop_from_regiment_source(named("Fourth fallback")) == other_province);
	CHECK(world.regiment_get_pop_from_regiment_source(named("Fifth fallback")) == full);
	CHECK(linked(full) == 3u);
	CHECK(errors.accumulated_warnings.find("via an owned province fallback") != std::string::npos);
	CHECK(errors.accumulated_warnings.find("from a foreign or unowned home") != std::string::npos);
}

TEST_CASE_METHOD(historical_oob_fixture, "Repeated homes, missing homes and shared OOB files preserve their national scope", "[historical_oob]") {
	auto& world = state->world;
	const auto local = province(1, nation);
	const auto abroad = province(2, foreign);
	const auto real = soldiers(local, 1000.0f);
	const auto low = soldiers(local, 50.0f);
	const auto foreign_low = soldiers(abroad, 50.0f);
	parse(nation, R"(
		army = { location = 1
			regiment = { name = "Repeated" type = infantry home = 1 home = 1 }
			regiment = { name = "Missing home" type = infantry }
			regiment = { name = "Invalid home" type = infantry home = 400 }
			regiment = { name = "Unmapped home" type = infantry home = 29 }
			regiment = { name = "Malformed type" home = 1 }
		}
	)", "first_oob.txt");
	const auto shared = R"(army = { location = 1 regiment = { name = "Shared" type = infantry home = 2 } })";
	parse(nation, shared, "shared_oob.txt");
	parse(foreign, shared, "shared_oob.txt");
	const auto before = world.regiment_get_pop_from_regiment_source(named("Repeated"));
	REQUIRE(before == real);
	finalize();

	CHECK(world.regiment_get_pop_from_regiment_source(named("Repeated")) == before);
	for(auto absent : {"Missing home", "Invalid home", "Unmapped home", "Malformed type"})
		CHECK_FALSE(bool(named(absent)));
	CHECK(linked(real) == 1u);
	CHECK(linked(low) == 1u);
	CHECK(linked(foreign_low) == 1u);
	for(auto n : {nation, foreign}) {
		auto armies = world.nation_get_army_control(n);
		for(auto membership : armies) {
			for(auto link : membership.get_army().get_army_membership()) {
				auto source = link.get_regiment().get_pop_from_regiment_source();
				CHECK(world.province_get_nation_from_province_ownership(source.get_province_from_pop_location()) == n);
			}
		}
	}
	CHECK(errors.accumulated_errors.find("Province id 400") != std::string::npos);
	CHECK(errors.accumulated_warnings.find("No fitting soldier pop") != std::string::npos);
}

TEST_CASE_METHOD(historical_oob_fixture, "Rebel sources still use their ordinary finalization before national exceptions", "[historical_oob]") {
	auto& world = state->world;
	const auto local = province(1, nation);
	const auto rebel_location = province(2, foreign);
	const auto low = soldiers(local, 50.0f);
	const auto rebel_source = soldiers(rebel_location, 1000.0f);
	const auto rebel_tag = world.create_national_identity();
	const auto rebel_nation = world.create_nation();
	world.try_create_identity_holder(rebel_nation, rebel_tag);
	state->national_definitions.rebel_id = rebel_tag;
	const auto faction = world.create_rebel_faction();
	world.force_create_pop_rebellion_membership(rebel_source, faction);
	parse(nation, R"(army = { location = 1 regiment = { name = "National" type = infantry home = 1 } })");
	parse(rebel_nation, R"(
		army = { location = 2
			regiment = { name = "Invalid rebel type" home = 2 }
			regiment = { name = "Supported rebel" type = infantry home = 2 }
			regiment = { name = "Unsupported rebel" type = infantry home = 2 }
		}
	)");
	finalize();
	REQUIRE(bool(named("Supported rebel")));
	const auto army = world.regiment_get_army_from_army_membership(named("Supported rebel"));
	CHECK(world.army_get_controller_from_army_rebel_control(army) == faction);
	CHECK(world.regiment_get_pop_from_regiment_source(named("Supported rebel")) == rebel_source);
	CHECK(!bool(world.army_get_controller_from_army_control(army)));
	CHECK_FALSE(bool(named("Unsupported rebel")));
	CHECK(world.regiment_get_pop_from_regiment_source(named("National")) == low);
	CHECK(linked(rebel_source) == 1u);
}

TEST_CASE_METHOD(historical_oob_fixture, "No OOB source is made from depleted, civilian or foreign POPs", "[historical_oob]") {
	const auto local = province(1, nation);
	const auto abroad = province(2, foreign);
	const auto depleted = soldiers(local, 1.0f);
	const auto civilian = soldiers(local, 5000.0f);
	state->world.pop_set_poptype(civilian, state->world.create_pop_type());
	const auto foreign_soldiers = soldiers(abroad, 5000.0f);
	parse(nation, R"(army = { location = 1 regiment = { name = "Unsupported" type = infantry home = 2 } })");
	finalize();
	CHECK_FALSE(bool(named("Unsupported")));
	CHECK(linked(depleted) == 0u);
	CHECK(linked(civilian) == 0u);
	CHECK(linked(foreign_soldiers) == 0u);
	CHECK(errors.accumulated_warnings.find("No fitting soldier pop") != std::string::npos);
}

TEST_CASE_METHOD(historical_oob_fixture, "Severely overloaded OOB sources retain finite recruitment and replacement capacity", "[historical_oob]") {
	auto& world = state->world;
	const auto local = province(1, nation);
	const auto abroad = province(2, foreign);
	const auto backing = soldiers(local, 5000.0f);
	constexpr int32_t count = 96;
	std::string script = "army = { location = 1";
	for(int32_t i = 0; i < count; ++i)
		script += " regiment = { name = \"Regiment " + std::to_string(i) + "\" type = infantry home = 1 }";
	parse(nation, script + " }");
	finalize();

	REQUIRE(linked(backing) == size_t(count));
	auto recruits = [&] { return command::can_start_land_unit_construction<false>(*state, nation, local, {}, infantry); };
	auto& definition = state->military_definitions.unit_base_definitions[infantry];
	definition.is_land = true;
	definition.active = true;
	world.nation_resize_active_unit(uint32_t(state->military_definitions.unit_base_definitions.size()));
	state->current_scene.game_in_progress = true;
	for(int32_t i = 0; i < count; ++i) {
		const auto regiment = named("Regiment " + std::to_string(i));
		REQUIRE(bool(regiment));
		CHECK(world.regiment_get_pop_from_regiment_source(regiment) == backing);
		CHECK(world.regiment_get_strength(regiment) == 1.0f);
	}
	{
		const auto restored = round_trip();
		const auto sources = restored->world.pop_get_regiment_source(backing);
		REQUIRE(size_t(sources.end() - sources.begin()) == size_t(count));
		for(auto source : sources)
			CHECK(restored->world.regiment_get_pop_from_regiment_source(source.get_regiment()) == backing);
	}
	CHECK(errors.accumulated_warnings.find("96 commitments, ordinary OOB capacity 3") != std::string::npos);
	CHECK(military::regiments_max_possible_from_province(*state, local) == 3);
	CHECK(military::regiments_created_from_province(*state, local) == count);
	CHECK_FALSE(recruits());

	// Understrength units make the AI skip upgrades and reach its per-POP construction loop.
	world.nation_resize_unit_stats(uint32_t(state->military_definitions.unit_base_definitions.size()));
	world.nation_set_owned_province_count(nation, 1);
	world.nation_set_active_regiments(nation, uint16_t(count));
	for(int32_t i = 0; i < 10; ++i)
		world.regiment_set_strength(named("Regiment " + std::to_string(i)), 0.75f);
	military::update_recruitable_regiments(*state, nation);
	ai::update_land_constructions(*state);
	CHECK(world.province_land_construction_size() == 0u);

	world.pop_set_size(backing, float((count - 1) * 2000));
	CHECK_FALSE(recruits());
	world.pop_set_size(backing, float(count * 2000));
	CHECK(recruits());
	world.province_set_nation_from_province_ownership(local, foreign);
	CHECK_FALSE(recruits());
	world.province_set_nation_from_province_ownership(local, nation);
	world.pop_set_poptype(backing, world.create_pop_type());
	CHECK_FALSE(recruits());
	world.pop_set_poptype(backing, state->culture_definitions.soldiers);
	CHECK(recruits());
	military::update_recruitable_regiments(*state, nation);
	ai::update_land_constructions(*state);
	REQUIRE(world.province_land_construction_size() == 1u);
	CHECK_FALSE(recruits());
	world.delete_province_land_construction(dcon::province_land_construction_id{dcon::province_land_construction_id::value_base_t(0)});
	world.pop_set_size(backing, 5000.0f);
	CHECK_FALSE(recruits());

	const auto damaged = named("Regiment 0");
	const auto army = world.regiment_get_army_from_army_membership(damaged);
	const auto first_survivor = named("Regiment 95");
	const auto second_survivor = named("Regiment 94");
	soldiers(local, 2000.0f);
	soldiers(abroad, 100000.0f);
	world.pop_set_size(backing, 8.0f);
	world.regiment_set_pending_combat_damage(damaged, 0.02f);
	military::apply_regiment_damage(*state);

	REQUIRE(world.regiment_is_valid(first_survivor));
	REQUIRE(world.regiment_is_valid(second_survivor));
	const auto replacement = world.regiment_get_pop_from_regiment_source(first_survivor);
	REQUIRE(bool(replacement));
	CHECK(world.pop_get_province_from_pop_location(replacement) == local);
	CHECK(world.pop_get_size(replacement) == 2000.0f);
	CHECK(world.regiment_get_pop_from_regiment_source(second_survivor) == replacement);
	CHECK(linked(replacement) == 2u);
	const auto membership = world.army_get_army_membership(army);
	CHECK(membership.end() - membership.begin() == 2);
	CHECK(world.pop_size() == 2u);
	CHECK_FALSE(bool(named("Regiment 93")));
	CHECK_FALSE(bool(named("Regiment 0")));
	CHECK_FALSE(recruits());
	military::delete_regiment_safe_wrapper(*state, first_survivor);
	CHECK(linked(replacement) == 1u);
	CHECK(recruits());
}

TEST_CASE_METHOD(historical_oob_fixture, "An exceptional regiment saves and uses the ordinary reinforcement and damage lifecycle", "[historical_oob]") {
	auto& world = state->world;
	const auto local = province(1, nation);
	const auto sea = province(2, {});
	state->province_definitions.first_sea_province = sea;
	const auto low = soldiers(local, 50.0f);
	parse(nation, R"(army = { location = 1 regiment = { name = "Fragile" type = infantry home = 1 } })");
	finalize();
	const auto regiment = named("Fragile");
	REQUIRE(bool(regiment));
	const auto army = world.regiment_get_army_from_army_membership(regiment);
	CHECK(world.regiment_get_strength(regiment) == 1.0f);

	{
		const auto restored = round_trip();
		CHECK(restored->world.regiment_get_pop_from_regiment_source(regiment) == low);
		CHECK(restored->world.regiment_get_army_from_army_membership(regiment) == army);
		CHECK(restored->world.army_get_controller_from_army_control(army) == nation);
		CHECK(restored->world.army_get_location_from_army_location(army) == local);
		CHECK(restored->to_string_view(restored->world.regiment_get_name(regiment)) == "Fragile");
		const auto sources = restored->world.pop_get_regiment_source(low);
		CHECK(sources.end() - sources.begin() == 1);
	}

	world.regiment_set_strength(regiment, 0.975f);
	world.regiment_set_pending_combat_damage(regiment, 0.025f);
	military::apply_regiment_damage(*state);
	CHECK(world.pop_get_size(low) == Approx(40.0f));
	const auto reinforce = military::estimate_reinforcement<military::interval_estimation::monthly,
		military::supply_estimation::full_supply_always, military::reinforcement_cap::capped_at_max_strength>(*state, regiment, 1.0f);
	CHECK(reinforce == Approx(0.025f));
	world.regiment_set_total_pending_reinforcement(regiment, reinforce);
	military::reinforce_regiments(*state);
	CHECK(world.regiment_get_strength(regiment) == 1.0f);

	soldiers(local, 2000.0f);
	world.force_create_army_location(army, sea);
	state->defines.alice_army_sea_transport_attrition = 11.0f;
	military::apply_monthly_attrition_to_army(*state, army);
	CHECK(world.regiment_get_pending_attrition_damage(regiment) == Approx(0.11f));
	military::apply_regiment_damage(*state);
	const auto replacement = world.regiment_get_pop_from_regiment_source(regiment);
	REQUIRE(bool(replacement));
	CHECK(world.pop_get_size(replacement) == 2000.0f);
	CHECK(world.regiment_get_strength(regiment) == Approx(0.89f));
	CHECK(world.regiment_get_army_from_army_membership(regiment) == army);
	CHECK(linked(replacement) == 1u);
	world.pop_set_size(replacement, 1.0f);
	military::apply_regiment_damage(*state);
	CHECK_FALSE(world.regiment_is_valid(regiment));
	CHECK(world.pop_size() == 0u);
}
