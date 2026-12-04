#include "catch2/catch.hpp"
#include "military.hpp"
#include "serialization.hpp"
#include "system_state.hpp"

namespace {
struct oob_pop_replacement_fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	dcon::nation_id nation = state->world.create_nation();
	dcon::nation_id foreign = state->world.create_nation();
	dcon::army_id army = state->world.create_army();
	dcon::unit_type_id infantry;

	oob_pop_replacement_fixture() {
		auto& world = state->world;
		world.force_create_army_control(army, nation);
		world.nation_resize_modifier_values(sys::national_mod_offsets::count);
		state->culture_definitions.soldiers = world.create_pop_type();
		state->defines.pop_min_size_for_regiment = 1000.f;
		state->defines.pop_size_per_regiment = 2000.f;
		state->defines.soldier_to_pop_damage = 0.2f;
		state->defines.combatloss_war_exhaustion = 0.4f;
		state->defines.alice_attrition_war_exhaustion = 0.8f;
		world.nation_set_recruitable_regiments(nation, 4);
		world.nation_set_modifier_values(nation, sys::national_mod_offsets::max_war_exhaustion, 1.f);
		auto& definitions = state->military_definitions.unit_base_definitions;
		definitions.resize(2);
		infantry = definitions.emplace_back(military::unit_definition{});
	}

	dcon::province_id province(dcon::nation_id owner, dcon::nation_id controller) {
		auto& world = state->world;
		const auto id = world.create_province();
		world.force_create_province_ownership(id, owner);
		world.force_create_province_control(id, controller);
		world.province_set_is_owner_core(id, true);
		return id;
	}

	dcon::pop_id soldiers(dcon::province_id province, float size) {
		auto& world = state->world;
		const auto id = world.create_pop();
		world.force_create_pop_location(id, province);
		world.pop_set_poptype(id, state->culture_definitions.soldiers);
		world.pop_set_size(id, size);
		return id;
	}

	dcon::regiment_id regiment(dcon::pop_id source = {}, dcon::army_id membership = {}) {
		auto& world = state->world;
		const auto id = world.create_regiment();
		world.regiment_set_type(id, infantry);
		world.regiment_set_strength(id, 1.f);
		world.force_create_army_membership(id, membership ? membership : army);
		if(source) {
			world.force_create_regiment_source(id, source);
		}
		return id;
	}

	size_t linked(dcon::pop_id pop) {
		const auto links = state->world.pop_get_regiment_source(pop);
		return size_t(links.end() - links.begin());
	}
};
}

TEST_CASE("A depleted source is replaced before the POP is erased", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	auto& w = f.state->world;
	const auto old_province = f.province(f.nation, f.nation);
	const auto target_province = f.province(f.nation, f.nation);
	const auto old = f.soldiers(old_province, 1.f);
	f.soldiers(target_province, 1000.f);
	const auto regiment = f.regiment(old);

	military::apply_regiment_damage(*f.state);

	CHECK(w.regiment_is_valid(regiment));
	const auto replacement = w.regiment_get_pop_from_regiment_source(regiment);
	CHECK(bool(replacement));
	if(!replacement) return;
	CHECK(w.pop_get_province_from_pop_location(replacement) == target_province);
	CHECK(w.pop_get_size(replacement) == 1000.f);
	CHECK(w.regiment_get_army_from_army_membership(regiment) == f.army);
	CHECK(w.regiment_get_type(regiment) == f.infantry);
	CHECK(f.linked(replacement) == 1u);
	CHECK(w.pop_size() == 1u);
}

TEST_CASE("All surviving regiments on a shared depleted POP resolve in the same update", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	auto& w = f.state->world;
	const auto old_province = f.province(f.nation, f.nation);
	const auto target_province = f.province(f.nation, f.nation);
	const auto foreign_province = f.province(f.foreign, f.foreign);
	const auto occupied = f.province(f.nation, f.foreign);
	const auto old = f.soldiers(old_province, 75.f);
	f.soldiers(target_province, 2000.f); // Two slots under ordinary recruitment.
	f.soldiers(foreign_province, 10000.f);
	f.soldiers(occupied, 10000.f);
	const auto first = f.regiment(old);
	const auto second = f.regiment(old);
	const auto third = f.regiment(old);
	w.regiment_set_pending_combat_damage(first, 0.0625f);
	w.regiment_set_pending_attrition_damage(second, 0.125f);
	w.regiment_set_pending_attrition_damage(third, 0.0625f);

	military::apply_regiment_damage(*f.state);

	CHECK(w.nation_get_war_exhaustion(f.nation) == Approx(0.04375f));
	CHECK_FALSE(w.regiment_is_valid(first));
	CHECK(w.regiment_get_pending_attrition_damage(second) == 0.f);
	CHECK(w.regiment_get_pending_attrition_damage(third) == 0.f);
	CHECK(w.regiment_is_valid(second));
	CHECK(w.regiment_is_valid(third));
	const auto source = w.regiment_get_pop_from_regiment_source(second);
	CHECK(bool(source));
	if(!source) return;
	CHECK(w.regiment_get_pop_from_regiment_source(third) == source);
	CHECK(w.pop_get_province_from_pop_location(source) == target_province);
	CHECK(w.pop_get_size(source) == 2000.f);
	CHECK(f.linked(source) == 2u);
	CHECK(w.pop_size() == 3u);
	auto members = w.army_get_army_membership(f.army);
	CHECK(members.end() - members.begin() == 2);
	w.for_each_pop([&](dcon::pop_id pop) {
		CHECK(w.pop_get_province_from_pop_location(pop) != old_province);
	});
}

TEST_CASE("Existing source-less and rebel cases keep their ordinary eligibility", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	auto& w = f.state->world;
	const auto recruiting_province = f.province(f.nation, f.nation);
	const auto foreign_province = f.province(f.foreign, f.foreign);
	const auto rebel_army = w.create_army();
	const auto depleted = f.soldiers(foreign_province, 1.f);
	const auto rebel = f.regiment(depleted, rebel_army);
	f.soldiers(recruiting_province, 1000.f);
	const auto fallback = f.regiment();
	const auto no_slot = f.regiment({}, rebel_army);

	military::apply_regiment_damage(*f.state);

	CHECK_FALSE(w.regiment_is_valid(rebel));
	CHECK_FALSE(w.regiment_is_valid(no_slot));
	CHECK(w.regiment_is_valid(fallback));
	const auto source = w.regiment_get_pop_from_regiment_source(fallback);
	CHECK(bool(source));
	if(!source) return;
	CHECK(w.pop_get_province_from_pop_location(source) == recruiting_province);
	CHECK(f.linked(source) == 1u);
	CHECK(w.pop_size() == 1u);
}

TEST_CASE("Two depleted POPs are erased without invalidating the replacements", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	auto& w = f.state->world;
	const auto first_province = f.province(f.nation, f.nation);
	const auto second_province = f.province(f.nation, f.nation);
	const auto replacement_province = f.province(f.nation, f.nation);
	const auto first = f.soldiers(first_province, 1.f);
	const auto second = f.soldiers(second_province, 1.f);
	f.soldiers(replacement_province, 2000.f);
	const auto first_regiment = f.regiment(first);
	const auto second_regiment = f.regiment(second);

	military::apply_regiment_damage(*f.state);

	CHECK(w.pop_size() == 1u);
	const auto source = w.regiment_get_pop_from_regiment_source(first_regiment);
	CHECK(bool(source));
	if(!source) return;
	CHECK(w.regiment_get_pop_from_regiment_source(second_regiment) == source);
	CHECK(w.pop_get_province_from_pop_location(source) == replacement_province);
	CHECK(f.linked(source) == 2u);

	auto restored = std::make_unique<sys::state>();
	std::vector<uint8_t> scenario(sys::sizeof_scenario_section(*f.state).total_size);
	const auto scenario_end = sys::write_scenario_section(scenario.data(), *f.state);
	CHECK(scenario_end == scenario.data() + scenario.size());
	CHECK(sys::read_scenario_section(scenario.data(), scenario_end, *restored) == scenario_end);
	std::vector<uint8_t> save(sys::sizeof_save_section(*f.state));
	const auto save_end = sys::write_save_section(save.data(), *f.state);
	CHECK(save_end == save.data() + save.size());
	CHECK(sys::read_save_section(save.data(), save_end, *restored) == save_end);
	auto& loaded = restored->world;
	CHECK(loaded.regiment_get_pop_from_regiment_source(first_regiment) == source);
	CHECK(loaded.regiment_get_pop_from_regiment_source(second_regiment) == source);
	CHECK(loaded.regiment_get_army_from_army_membership(first_regiment) == f.army);
	CHECK(loaded.pop_get_province_from_pop_location(source) == replacement_province);
	const auto sources = loaded.pop_get_regiment_source(source);
	CHECK(sources.end() - sources.begin() == 2);
}

TEST_CASE("DataContainer explicitly distinguishes creating and replacing a regiment source", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	auto& w = f.state->world;
	const auto old_province = f.province(f.nation, f.nation);
	const auto recruiting = f.province(f.nation, f.nation);
	const auto old = f.soldiers(old_province, 1.f);
	const auto target = f.soldiers(recruiting, 1000.f);
	const auto regiment = f.regiment(old);

	CHECK_FALSE(bool(w.try_create_regiment_source(regiment, target)));
	CHECK(w.regiment_get_pop_from_regiment_source(regiment) == old);
	CHECK(f.linked(old) == 1u);
	CHECK(f.linked(target) == 0u);

	w.regiment_set_pop_from_regiment_source(regiment, target);
	CHECK(f.linked(old) == 0u);
	CHECK(f.linked(target) == 1u);
	w.delete_pop(old);
	const auto live = w.regiment_get_pop_from_regiment_source(regiment);
	CHECK(bool(live));
	if(!live) return;
	CHECK(w.pop_get_province_from_pop_location(live) == recruiting);
	CHECK(f.linked(live) == 1u);
}

TEST_CASE("A depleted national source without a replacement removes its regiment", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	auto& w = f.state->world;
	const auto local = f.province(f.nation, f.nation);
	const auto occupied = f.province(f.nation, f.foreign);
	const auto foreign = f.province(f.foreign, f.foreign);
	const auto source = f.soldiers(local, 1.f);
	f.soldiers(local, 999.f);
	f.soldiers(occupied, 10000.f);
	f.soldiers(foreign, 10000.f);
	const auto regiment = f.regiment(source);

	military::apply_regiment_damage(*f.state);

	CHECK_FALSE(w.regiment_is_valid(regiment));
	const auto members = w.army_get_army_membership(f.army);
	CHECK(members.begin() == members.end());
	CHECK(w.pop_size() == 3u);
	w.for_each_pop([&](dcon::pop_id pop) {
		CHECK(w.pop_get_size(pop) > 1.f);
		CHECK(f.linked(pop) == 0u);
	});
}

TEST_CASE("Healthy regiments debit combat and attrition once", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	auto& w = f.state->world;
	const auto recruiting = f.province(f.nation, f.nation);
	const auto source = f.soldiers(recruiting, 10000.f);
	const auto regiment = f.regiment(source);
	w.nation_set_modifier_values(f.nation, sys::national_mod_offsets::soldier_to_pop_loss, 0.05f);
	w.nation_set_war_exhaustion(f.nation, 0.03f);
	w.regiment_set_pending_combat_damage(regiment, 0.25f);
	w.regiment_set_pending_attrition_damage(regiment, 0.5f);

	military::apply_regiment_damage(*f.state);

	CHECK(w.pop_get_size(source) == Approx(9775.f));
	CHECK(w.nation_get_war_exhaustion(f.nation) == Approx(0.155f));
	CHECK(w.regiment_get_pending_combat_damage(regiment) == 0.f);
	CHECK(w.regiment_get_pending_attrition_damage(regiment) == 0.f);
	CHECK(w.regiment_get_strength(regiment) == 1.f);
	CHECK(w.regiment_get_pop_from_regiment_source(regiment) == source);
	CHECK(f.linked(source) == 1u);

	military::apply_regiment_damage(*f.state);

	CHECK(w.pop_get_size(source) == Approx(9775.f));
	CHECK(w.nation_get_war_exhaustion(f.nation) == Approx(0.155f));
}

TEST_CASE("A source-less regiment uses remaining capacity after losses", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	auto& w = f.state->world;
	const auto local = f.province(f.nation, f.nation);
	const auto first = f.soldiers(local, 2000.f);
	const auto second = f.soldiers(local, 1000.f);
	const auto incumbent = f.regiment(first);
	const auto orphan = f.regiment();
	w.regiment_set_pending_combat_damage(incumbent, 0.125f);
	w.regiment_set_pending_attrition_damage(orphan, 0.25f);

	military::apply_regiment_damage(*f.state);

	CHECK(w.regiment_get_pop_from_regiment_source(incumbent) == first);
	CHECK(w.regiment_get_pop_from_regiment_source(orphan) == second);
	CHECK(w.pop_get_size(first) == Approx(1950.f));
	CHECK(w.pop_get_size(second) == 1000.f);
	CHECK(w.regiment_get_pending_combat_damage(incumbent) == 0.f);
	CHECK(w.regiment_get_pending_attrition_damage(orphan) == 0.f);
	CHECK(w.nation_get_war_exhaustion(f.nation) == Approx(0.0625f));
	CHECK(f.linked(first) == 1u);
	CHECK(f.linked(second) == 1u);
}

TEST_CASE("Source selection precedes POP ID compaction", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	auto& w = f.state->world;
	const auto local = f.province(f.nation, f.nation);
	const auto depleted = f.soldiers(local, 1.f);
	f.soldiers(local, 1250.f);
	f.soldiers(local, 1500.f);
	const auto regiment = f.regiment(depleted);

	military::apply_regiment_damage(*f.state);

	const auto source = w.regiment_get_pop_from_regiment_source(regiment);
	CHECK(bool(source));
	if(!source) return;
	CHECK(w.pop_get_size(source) == 1250.f);
	CHECK(f.linked(source) == 1u);
	CHECK(w.pop_size() == 2u);
}

TEST_CASE("Source repair skips dying POPs even with a permissive recruitment define", "[oob_pop_replacement]") {
	oob_pop_replacement_fixture f;
	f.state->defines.pop_min_size_for_regiment = 1.f;
	auto& w = f.state->world;
	const auto province = f.province(f.nation, f.nation);
	const auto dying = f.soldiers(province, 1.f);
	const auto recruiting = f.soldiers(province, 1000.f);
	const auto orphan = f.regiment();

	military::apply_regiment_damage(*f.state);

	CHECK(w.regiment_get_pop_from_regiment_source(orphan) == recruiting);
	CHECK(f.linked(dying) == 0u);
	CHECK(f.linked(recruiting) == 1u);
	CHECK(w.pop_size() == 2u);
}
