#include "parsers_declarations.hpp"
#include "military_templates.hpp"

namespace parsers {

void register_cb_type(std::string_view name, token_generator& gen, error_handler& err, scenario_building_context& context) {
	auto existing_it = context.map_of_cb_types.find(std::string(name));

	auto id = [&]() {
		if(existing_it != context.map_of_cb_types.end()) {
			existing_it->second.generator_state = gen;
			return existing_it->second.id;
		}
		auto new_id = context.state.world.create_cb_type();
		context.map_of_cb_types.insert_or_assign(std::string(name), pending_cb_content{gen, new_id});
		return new_id;
	}();

	auto name_id = text::find_or_add_key(context.state, name, false);
	auto name_desc = std::string(name) + "_desc";
	auto name_setup = std::string(name) + "_setup";
	auto name_cond = std::string(name) + "_short";
	context.state.world.cb_type_set_name(id, name_id);
	context.state.world.cb_type_set_short_desc(id, text::find_or_add_key(context.state, name_desc, false));
	context.state.world.cb_type_set_long_desc(id, text::find_or_add_key(context.state, name_setup, false));
	context.state.world.cb_type_set_shortest_desc(id, text::find_or_add_key(context.state, name_cond, false));
	context.state.world.cb_type_set_construction_speed(id, 1.0f);

	uint32_t special_flags = 0;
	if(is_fixed_token_ci(name.data(), name.data() + name.length(), "uninstall_communist_gov_cb"))
		context.state.military_definitions.uninstall_communist_gov = id;
	else if(is_fixed_token_ci(name.data(), name.data() + name.length(), "liberate_country"))
		context.state.military_definitions.liberate = id;
	else if(is_fixed_token_ci(name.data(), name.data() + name.length(), "status_quo"))
		context.state.military_definitions.standard_status_quo = id;

	context.state.world.cb_type_set_type_bits(id, special_flags);

	gen.discard_group();
}

void make_trait(std::string_view name, token_generator& gen, error_handler& err, scenario_building_context& context) {

	dcon::leader_trait_id new_id = context.state.world.create_leader_trait();
	auto name_id = text::find_or_add_key(context.state, name, false);

	context.state.world.leader_trait_set_name(new_id, name_id);
	context.map_of_leader_traits.insert_or_assign(std::string(name), new_id);

	trait_context new_context{context, new_id};
	parse_trait(gen, err, new_context);
}
void personality_traits_set(token_generator& gen, error_handler& err, scenario_building_context& context) {
	parse_traits_set(gen, err, context);
}
void background_traits_set(token_generator& gen, error_handler& err, scenario_building_context& context) {
	context.state.military_definitions.first_background_trait =
			dcon::leader_trait_id(dcon::leader_trait_id::value_base_t(context.state.world.leader_trait_size()));
	parse_traits_set(gen, err, context);
}

void make_base_units(scenario_building_context& context) {
	{
		dcon::unit_type_id army_base_id =
				dcon::unit_type_id(dcon::unit_type_id::value_base_t(context.state.military_definitions.unit_base_definitions.size()));
		context.state.military_definitions.unit_base_definitions.emplace_back();

		auto name_id = text::find_or_add_key(context.state, "army_base", false);
		context.state.military_definitions.unit_base_definitions.back().name = name_id;
		context.state.military_definitions.unit_base_definitions.back().is_land = true;
		context.state.military_definitions.unit_base_definitions.back().active = false;
		context.map_of_unit_types.insert_or_assign(std::string("army_base"), army_base_id);
		context.state.military_definitions.base_army_unit = army_base_id;
	}
	{
		dcon::unit_type_id navy_base_id =
				dcon::unit_type_id(dcon::unit_type_id::value_base_t(context.state.military_definitions.unit_base_definitions.size()));
		context.state.military_definitions.unit_base_definitions.emplace_back();

		auto name_id = text::find_or_add_key(context.state, "navy_base", false);
		context.state.military_definitions.unit_base_definitions.back().name = name_id;
		context.state.military_definitions.unit_base_definitions.back().is_land = false;
		context.state.military_definitions.unit_base_definitions.back().active = false;
		context.map_of_unit_types.insert_or_assign(std::string("navy_base"), navy_base_id);
		context.state.military_definitions.base_naval_unit = navy_base_id;
	}
}

void make_unit(std::string_view name, token_generator& gen, error_handler& err, scenario_building_context& context) {
	dcon::unit_type_id new_id =
			dcon::unit_type_id(dcon::unit_type_id::value_base_t(context.state.military_definitions.unit_base_definitions.size()));
	context.state.military_definitions.unit_base_definitions.emplace_back();

	auto name_id = text::find_or_add_key(context.state, name, false);

	context.state.military_definitions.unit_base_definitions.back() = parsers::parse_unit_definition(gen, err, context);
	context.state.military_definitions.unit_base_definitions.back().name = name_id;

	context.map_of_unit_types.insert_or_assign(std::string(name), new_id);

	if(context.state.military_definitions.unit_base_definitions.back().active
		&& context.state.military_definitions.unit_base_definitions.back().primary_culture == false
		&& context.state.military_definitions.unit_base_definitions.back().type == military::unit_type::infantry) {
		context.state.military_definitions.irregular = new_id;
	}
	if(context.state.military_definitions.unit_base_definitions.back().active
		&& (context.state.military_definitions.unit_base_definitions.back().type == military::unit_type::support
		|| context.state.military_definitions.unit_base_definitions.back().type == military::unit_type::special)) {
		context.state.military_definitions.artillery = new_id;
	}

	// by name
	if(!bool(context.state.military_definitions.irregular) && name == "irregular") {
		context.state.military_definitions.irregular = new_id;
		err.accumulated_warnings += "Fallbacking to detecting an irregular from name " + err.file_name + "\n";
	}
	if(!bool(context.state.military_definitions.artillery) && name == "artillery") {
		context.state.military_definitions.artillery = new_id;
		err.accumulated_warnings += "Fallbacking to detecting an artillery from name " + err.file_name + "\n";
	}
}

dcon::trigger_key cb_allowed_states(token_generator& gen, error_handler& err, individual_cb_context& context) {
	trigger_building_context t_context{context.outer_context, trigger::slot_contents::state, trigger::slot_contents::nation,
			trigger::slot_contents::nation};
	return make_trigger(gen, err, t_context);
}
dcon::trigger_key cb_allowed_crisis_states(token_generator& gen, error_handler& err, individual_cb_context& context) {
	trigger_building_context t_context{context.outer_context, trigger::slot_contents::state, trigger::slot_contents::nation,
			trigger::slot_contents::nation};
	return make_trigger(gen, err, t_context);
}
dcon::trigger_key cb_allowed_substates(token_generator& gen, error_handler& err, individual_cb_context& context) {
	trigger_building_context t_context{context.outer_context, trigger::slot_contents::state, trigger::slot_contents::nation,
			trigger::slot_contents::nation};
	return make_trigger(gen, err, t_context);
}
dcon::trigger_key cb_allowed_countries(token_generator& gen, error_handler& err, individual_cb_context& context) {
	trigger_building_context t_context{context.outer_context, trigger::slot_contents::nation, trigger::slot_contents::nation,
			trigger::slot_contents::nation};
	return make_trigger(gen, err, t_context);
}
dcon::trigger_key cb_can_use(token_generator& gen, error_handler& err, individual_cb_context& context) {
	trigger_building_context t_context{context.outer_context, trigger::slot_contents::nation, trigger::slot_contents::nation,
			trigger::slot_contents::nation};
	return make_trigger(gen, err, t_context);
}
dcon::effect_key cb_on_add(token_generator& gen, error_handler& err, individual_cb_context& context) {
	effect_building_context t_context{context.outer_context, trigger::slot_contents::nation, trigger::slot_contents::nation,
			trigger::slot_contents::nation};
	return make_effect(gen, err, t_context);
}
dcon::effect_key cb_on_po_accepted(token_generator& gen, error_handler& err, individual_cb_context& context) {
	effect_building_context t_context{context.outer_context, trigger::slot_contents::nation, trigger::slot_contents::nation,
			trigger::slot_contents::nation};
	return make_effect(gen, err, t_context);
}

void make_oob_army(token_generator& gen, error_handler& err, oob_file_context& context) {
	auto id = context.outer_context.state.world.create_army();
	auto rebel_nid = context.outer_context.state.national_definitions.rebel_id;
	auto rebel_nation = context.outer_context.state.world.national_identity_get_nation_from_identity_holder(rebel_nid);
	dcon::nation_id army_controller;
	// if army is controlled by rebel, use nation ID 0 for army controller. Add it to vector to apply rebel factions to it later
	if(rebel_nation == context.nation_for) {
		army_controller = dcon::nation_id{ };
	}
	else {
		army_controller = context.nation_for;
	}
	
	context.outer_context.state.world.force_create_army_control(id, army_controller);
	oob_file_army_context new_context{ context.outer_context, id, army_controller };
	parse_oob_army(gen, err, new_context);

	// and check they have correct unit types
	auto p = context.outer_context.state.world.army_get_location_from_army_location(id);
	for(auto m : context.outer_context.state.world.army_get_army_membership(id)) {
		if(!bool(m.get_regiment().get_type())) {
			auto name = context.outer_context.state.world.province_get_name(p);
			err.accumulated_errors += "Army defined in " + text::produce_simple_string(context.outer_context.state, name) + " has a regiment, that does not have a valid type (" + err.file_name + ")\n";
		}
	}
}
void make_oob_navy(token_generator& gen, error_handler& err, oob_file_context& context) {
	auto id = context.outer_context.state.world.create_navy();
	context.outer_context.state.world.force_create_navy_control(id, context.nation_for);
	oob_file_navy_context new_context{context.outer_context, id, context.nation_for};
	parse_oob_navy(gen, err, new_context);

	// and check they have correct unit types
	auto p = context.outer_context.state.world.navy_get_location_from_navy_location(id);
	for(auto m : context.outer_context.state.world.navy_get_navy_membership(id)) {
		if(!bool(m.get_ship().get_type())) {
			auto name = context.outer_context.state.world.province_get_name(p);
			err.accumulated_errors += "Navy defined in " + text::produce_simple_string(context.outer_context.state, name) + " has a ship, that does not have a valid type (" + err.file_name + ")\n";
		}
	}
}
void make_oob_regiment(token_generator& gen, error_handler& err, oob_file_army_context& context) {
	auto id = context.outer_context.state.world.create_regiment();
	context.outer_context.state.world.regiment_set_strength(id, 1.0f);
	context.outer_context.state.world.regiment_set_org(id, 1.0f);
	context.outer_context.state.world.force_create_army_membership(id, context.id);
	oob_file_regiment_context new_context{context.outer_context, id};
	parse_oob_regiment(gen, err, new_context);
	// clean up regiments with invalid unit type
	if(!bool(context.outer_context.state.world.regiment_get_type(id))) {
		context.outer_context.map_of_rebel_regiment_homes.erase(id);
		context.outer_context.state.world.delete_regiment(id);
	} else if(new_context.deferred_home_line != 0 && !context.outer_context.state.world.regiment_get_pop_from_regiment_source(id)) {
		context.outer_context.pending_national_oob_sources.emplace_back(id, rebel_regiment_parse_data{new_context.deferred_home, new_context.deferred_home_line, err.file_name});
	}
}

namespace {
struct historical_oob_source {
	dcon::pop_id pop{};
	float size = 0.0f;
	int32_t used = 0;
	int32_t slots = 1;
};

historical_oob_source find_historical_oob_source(sys::state& state, dcon::nation_id nation, dcon::province_id home) {
	auto& world = state.world;
	historical_oob_source best;
	// Compare load fractions exactly. On a tie, prefer the larger POP, then the
	// first owned province in engine order, then the lower POP ID within that province.
	auto consider_province = [&](dcon::province_id province) {
		for(auto location : world.province_get_pop_location(province)) {
			const auto pop = location.get_pop().id;
			const auto size = world.pop_get_size(pop);
			if(world.pop_get_poptype(pop) != state.culture_definitions.soldiers || !(size > 1.0f))
				continue;

			const auto regiments = world.pop_get_regiment_source(pop);
			const auto construction = world.pop_get_province_land_construction(pop);
			const auto used = int32_t((regiments.end() - regiments.begin()) + (construction.end() - construction.begin()));
			const auto slots = int32_t(size / state.defines.pop_size_per_regiment + 1.0f);

			const auto load = int64_t(used) * best.slots;
			const auto best_load = int64_t(best.used) * slots;
			const bool same_province = best.pop && world.pop_get_province_from_pop_location(best.pop) == province;
			if(!best.pop || load < best_load || (load == best_load && (size > best.size ||
						(size == best.size && same_province && pop.index() < best.pop.index())))) {
				best = {pop, size, used, slots};
			}
		}
	};

	if(world.province_get_nation_from_province_ownership(home) == nation) {
		consider_province(home);
		if(best.pop)
			return best;
	}

	for(auto ownership : world.nation_get_province_ownership(nation)) {
		consider_province(ownership.get_province());
	}
	return best;
}
}

void finalize_oob_regiments(error_handler& err, scenario_building_context& context) {
	// apply regiments which are set to be under rebel control at start date. Does not create new rebel factions, but uses existing ones
	for(auto reg_prov : context.map_of_rebel_regiment_homes) {
		auto rebel_reg = reg_prov.first;
		auto prov = reg_prov.second.home_prov;
		auto reb_army = context.state.world.regiment_get_army_from_army_membership(rebel_reg);
		auto reb_army_fac = context.state.world.army_get_controller_from_army_rebel_control(reb_army);

		auto rebel_pop = military::find_available_soldier_parsing(context.state, prov, [&](sys::state& state, dcon::pop_id pop) {

			auto reb_fac = state.world.pop_get_rebel_faction_from_pop_rebellion_membership(pop);
			// if the army rebel faction is not set yet, or the pop rebel faction is the same as the army one, proceed and attempt to use this pop as pop source
			return bool(reb_fac) && (!bool(reb_army_fac) || reb_fac == reb_army_fac);
		});
		if(bool(rebel_pop)) {
			context.state.world.force_create_regiment_source(rebel_reg, rebel_pop);
			if(!bool(reb_army_fac)) {
				auto pop_rebel_faction = context.state.world.pop_get_rebel_faction_from_pop_rebellion_membership(rebel_pop);
				context.state.world.army_set_controller_from_army_rebel_control(reb_army, pop_rebel_faction);
			}
		}
		// no rebel pop available
		else {
			context.state.world.delete_regiment(rebel_reg);
			err.accumulated_warnings +=
				"Not enough available pops in province are a member of a rebel faction to spawn a rebel brigade (" + reg_prov.second.file_name + " line " + std::to_string(reg_prov.second.line_num) + ")\n";
		}

	}

	auto& state = context.state;
	auto& world = state.world;
	// Ordinary national and rebel assignments have already reserved their slots.
	// Keep parse order among the remaining national regiments.
	for(auto const& [regiment, origin] : context.pending_national_oob_sources) {
		if(world.regiment_get_pop_from_regiment_source(regiment))
			continue;

		const auto army = world.regiment_get_army_from_army_membership(regiment);
		const auto nation = world.army_get_controller_from_army_control(army);
		const auto source = origin.home_prov && nation
			? find_historical_oob_source(state, nation, origin.home_prov)
			: historical_oob_source{};
		const auto reference = " (" + origin.file_name + " line " + std::to_string(origin.line_num) + ")\n";
		if(!source.pop) {
			err.accumulated_warnings += "No fitting soldier pop in any owned province to form a regiment" + reference;
			continue;
		}

		world.regiment_set_pop_from_regiment_source(regiment, source.pop);
		const bool below_threshold = source.size < state.defines.pop_min_size_for_regiment;
		const auto source_province = world.pop_get_province_from_pop_location(source.pop);
		const bool foreign_home = world.province_get_nation_from_province_ownership(origin.home_prov) != nation;
		err.accumulated_warnings += std::string(below_threshold ? "Historical OOB regiment assigned below the soldier POP threshold"
			: source.used >= source.slots ? "Historical OOB regiment assigned above soldier POP capacity"
			: "Historical OOB regiment assigned within ordinary capacity after parsing")
			+ (source_province != origin.home_prov ? " via an owned province fallback" : "")
			+ (foreign_home ? " from a foreign or unowned home" : "")
			+ "; POP " + std::to_string(source.pop.index()) + " has " + std::to_string(source.used + 1)
			+ " commitments, ordinary OOB capacity " + std::to_string(below_threshold ? 0 : source.slots) + reference;
	}
	context.pending_national_oob_sources.clear();

	world.for_each_regiment([&](auto regiment) {
		if(!world.regiment_get_pop_from_regiment_source(regiment)) {
			world.delete_regiment(regiment);
		}
	});
}

void make_oob_ship(token_generator& gen, error_handler& err, oob_file_navy_context& context) {
	auto id = context.outer_context.state.world.create_ship();
	context.outer_context.state.world.ship_set_strength(id, 1.0f);
	context.outer_context.state.world.ship_set_org(id, 1.0f);
	context.outer_context.state.world.force_create_navy_membership(id, context.id);
	oob_file_ship_context new_context{context.outer_context, id};
	parse_oob_ship(gen, err, new_context);
	if(!context.outer_context.state.world.ship_get_type(id)) {
		context.outer_context.state.world.delete_ship(id);
	}
}
oob_leader make_army_leader(token_generator& gen, error_handler& err, oob_file_army_context& context) {
	oob_file_context new_context{context.outer_context, context.nation_for};
	return parse_oob_leader(gen, err, new_context);
}
oob_leader make_navy_leader(token_generator& gen, error_handler& err, oob_file_navy_context& context) {
	oob_file_context new_context{ context.outer_context, context.nation_for };
	return parse_oob_leader(gen, err, new_context);
}

} // namespace parsers
