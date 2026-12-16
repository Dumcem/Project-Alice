#include <chrono>
#include <filesystem>
#include <fstream>

#include <string_view>
#include "catch2/catch.hpp"
#include "ai.hpp"
#include "commands.hpp"
#include "culture.hpp"
#include "logistics.hpp"
#include "effect_parsing.hpp"
#include "effects.hpp"
#include "events.hpp"
#include "military.hpp"
#include "province.hpp"
#include "serialization.hpp"
#include "system_state.hpp"
#include "triggers.hpp"

namespace {

using scripted_slot = trigger::slot_contents;
constexpr auto scripted_naval_base = uint8_t(economy::province_building_type::naval_base);

struct scripted_navy_fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	dcon::nation_id owner = state->world.create_nation();
	dcon::nation_id occupier = state->world.create_nation();
	dcon::nation_id recipient = state->world.create_nation();
	dcon::province_id port = state->world.create_province();
	dcon::province_id inland = state->world.create_province();
	dcon::province_id unowned = state->world.create_province();
	dcon::province_id sea = state->world.create_province();
	parsers::scenario_building_context context{ *state };
	dcon::unit_type_id cruiser;
	dcon::unit_type_id transport;
	dcon::unit_type_id infantry;

	scripted_navy_fixture() {
		auto& world = state->world;
		state->current_scene.game_in_progress = true;
		state->province_definitions.first_sea_province = sea;
		world.province_resize_building_level(economy::max_building_types);
		world.province_set_is_coast(port, true);
		world.province_set_port_to(port, sea);
		world.province_set_is_colonial(port, true);
		world.province_set_nation_from_province_ownership(port, owner);
		world.province_set_nation_from_province_control(port, occupier);
		world.province_set_nation_from_province_ownership(inland, owner);
		world.province_set_nation_from_province_control(inland, owner);
		world.nation_set_capital(owner, inland);
		world.province_set_continent(port, world.create_modifier());
		world.province_set_connected_region_id(port, 1);

		auto& definitions = state->military_definitions.unit_base_definitions;
		definitions.resize(2);
		military::unit_definition def;
		def.is_land = false;
		def.active = false;
		def.type = military::unit_type::big_ship;
		def.min_port_level = 4;
		def.can_build_overseas = false;
		def.supply_consumption_score = 3;
		cruiser = definitions.emplace_back(def);
		def.type = military::unit_type::transport;
		def.supply_consumption_score = 1;
		transport = definitions.emplace_back(def);
		def.is_land = true;
		infantry = definitions.emplace_back(def);
		world.nation_resize_active_unit(uint32_t(definitions.size()));
		world.nation_resize_modifier_values(sys::national_mod_offsets::count);
		world.nation_set_modifier_values(occupier, sys::national_mod_offsets::naval_unit_start_experience, 40.f);
		world.nation_set_disarmed_until(occupier, sys::date(10));
		world.nation_set_treasury(occupier, 500.0f);

		context.map_of_unit_types.emplace("test_cruiser", cruiser);
		context.map_of_unit_types.emplace("test_transport", transport);
		context.map_of_unit_types.emplace("test_infantry", infantry);
		context.original_id_to_prov_id_map.resize(14);
		context.original_id_to_prov_id_map[10] = port;
		context.original_id_to_prov_id_map[11] = inland;
		context.original_id_to_prov_id_map[12] = sea;
	}

	dcon::effect_key compile(std::string_view script, parsers::error_handler& errors, scripted_slot main,
			scripted_slot this_slot = scripted_slot::empty, scripted_slot from_slot = scripted_slot::empty) {
		parsers::effect_building_context effect_context{ context, main, this_slot, from_slot };
		parsers::token_generator generator{ script.data(), script.data() + script.size() };
		return parsers::make_effect(generator, errors, effect_context);
	}

	dcon::effect_key compile(std::string_view script, scripted_slot main, scripted_slot this_slot = scripted_slot::empty,
			scripted_slot from_slot = scripted_slot::empty) {
		parsers::error_handler errors("scripted naval fixture");
		auto key = compile(script, errors, main, this_slot, from_slot);
		INFO(errors.accumulated_errors);
		REQUIRE(errors.accumulated_errors.empty());
		REQUIRE(bool(key));
		return key;
	}

	void run(dcon::effect_key key, int32_t primary, int32_t this_slot = -1, int32_t from_slot = -1) {
		effect::execute(*state, key, primary, this_slot, from_slot, 1, 2);
	}
};

void check_scripted_fleet(sys::state const& state, dcon::navy_id navy, dcon::nation_id nation,
		dcon::province_id location, dcon::unit_type_id type) {
	auto const& world = state.world;
	REQUIRE(world.navy_is_valid(navy));
	CHECK(world.navy_get_controller_from_navy_control(navy) == nation);
	CHECK(world.navy_get_location_from_navy_location(navy) == location);
	auto ships = world.navy_get_navy_membership(navy);
	REQUIRE(ships.end() - ships.begin() == 1);
	auto ship = (*ships.begin()).get_ship();
	CHECK(ship.get_type() == type);
	CHECK(ship.get_navy_from_navy_membership() == navy);
	CHECK(ship.get_strength() == 1.0f);
	CHECK(ship.get_org() == 1.0f);
	CHECK(ship.get_experience() == 0.0f);
}

}

TEST_CASE_METHOD(scripted_navy_fixture, "Scripted naval grants use current control at execution", "[scripted_navy]") {
	auto key = compile("sub_unit = { type = test_cruiser value = current } }", scripted_slot::province);

	REQUIRE(province::is_overseas(*state, port));
	REQUIRE(state->world.province_get_building_level(port, scripted_naval_base) == 0);
	REQUIRE(state->world.nation_get_disarmed_until(occupier) > state->current_date);
	REQUIRE_FALSE(state->world.nation_get_active_unit(occupier, cruiser));
	REQUIRE_FALSE(command::can_start_naval_unit_construction(*state, occupier, port, cruiser, {}));
	run(key, trigger::to_generic(port));
	run(key, trigger::to_generic(port));

	check_scripted_fleet(*state, dcon::navy_id{ 0 }, occupier, port, cruiser);
	check_scripted_fleet(*state, dcon::navy_id{ 1 }, occupier, port, cruiser);
	CHECK(state->world.nation_get_treasury(occupier) == 500.0f);
	CHECK(state->world.province_naval_construction_size() == 0);

	// Change the legal owner while leaving the occupier, then transfer both relationships.
	state->world.province_set_nation_from_province_ownership(port, recipient);
	run(key, trigger::to_generic(port));
	check_scripted_fleet(*state, dcon::navy_id{ 2 }, occupier, port, cruiser);
	state->world.province_set_nation_from_province_control(port, recipient);
	run(key, trigger::to_generic(port));
	check_scripted_fleet(*state, dcon::navy_id{ 3 }, recipient, port, cruiser);

	auto grant_after_control = compile(
			"change_controller = FROM sub_unit = { type = test_cruiser value = current } }",
			scripted_slot::province, scripted_slot::empty, scripted_slot::nation);
	run(grant_after_control, trigger::to_generic(inland), -1, trigger::to_generic(recipient));
	CHECK(state->world.province_get_nation_from_province_ownership(inland) == owner);
	check_scripted_fleet(*state, dcon::navy_id{ 4 }, recipient, inland, cruiser);
}

TEST_CASE_METHOD(scripted_navy_fixture, "Explicit scripted destinations preserve the executing nation", "[scripted_navy]") {
	auto this_key = compile("sub_unit = { type = test_cruiser value = THIS } }",
			scripted_slot::nation, scripted_slot::province);
	auto nested_this = compile("owner = { sub_unit = { type = test_cruiser value = THIS } } }",
			scripted_slot::province, scripted_slot::province);
	auto from_key = compile("sub_unit = { type = test_transport value = FROM } }",
			scripted_slot::nation, scripted_slot::empty, scripted_slot::province);
	auto numeric_key = compile("sub_unit = { type = test_cruiser value = 12 } }", scripted_slot::nation);
	auto current_key = compile("sub_unit = { type = test_transport value = current } }", scripted_slot::province);
	auto actor = trigger::to_generic(recipient);

	run(this_key, actor, trigger::to_generic(port));
	run(from_key, actor, -1, trigger::to_generic(inland));
	run(numeric_key, actor);
	run(from_key, actor, -1, trigger::to_generic(unowned));
	run(current_key, trigger::to_generic(inland));
	run(current_key, trigger::to_generic(sea));
	run(current_key, trigger::to_generic(unowned));

	run(nested_this, trigger::to_generic(port), trigger::to_generic(port));

	REQUIRE(state->world.navy_size() == 6);
	check_scripted_fleet(*state, dcon::navy_id{ 0 }, recipient, port, cruiser);
	check_scripted_fleet(*state, dcon::navy_id{ 1 }, recipient, inland, transport);
	check_scripted_fleet(*state, dcon::navy_id{ 2 }, recipient, sea, cruiser);
	check_scripted_fleet(*state, dcon::navy_id{ 3 }, recipient, unowned, transport);
	check_scripted_fleet(*state, dcon::navy_id{ 4 }, owner, inland, transport);
	check_scripted_fleet(*state, dcon::navy_id{ 5 }, owner, port, cruiser);
}

TEST_CASE_METHOD(scripted_navy_fixture, "Queued events retain the provinces for scripted THIS and FROM", "[scripted_navy]") {
	parsers::error_handler errors("queued naval fixture");
	std::string_view provincial = "id = 41 is_triggered_only = yes immediate = { "
			"owner = { sub_unit = { type = test_cruiser value = THIS } country_event = 42 } } }";
	std::string_view national = "id = 42 is_triggered_only = yes immediate = { sub_unit = { type = test_transport value = FROM } } }";
	parsers::token_generator provincial_tokens(provincial.data(), provincial.data() + provincial.size());
	parsers::token_generator national_tokens(national.data(), national.data() + national.size());
	parsers::scan_province_event(provincial_tokens, errors, context);
	parsers::scan_country_event(national_tokens, errors, context);
	auto key = compile("province_event = { id = 41 } }", errors, scripted_slot::province, scripted_slot::province);
	parsers::commit_pending_events(errors, context);
	INFO(errors.accumulated_errors);
	REQUIRE(errors.accumulated_errors.empty());
	REQUIRE(bool(key));

	state->current_date = sys::date(1);
	state->defines.alice_max_event_iterations = 4;
	run(key, trigger::to_generic(port), trigger::to_generic(port));
	REQUIRE(state->future_p_event.size() == size_t{ 1 });
	CHECK(state->world.navy_size() == 0);
	event::update_future_events(*state);
	CHECK(state->future_p_event.empty());
	CHECK(state->future_n_event.empty());
	REQUIRE(state->world.navy_size() == 2);
	check_scripted_fleet(*state, dcon::navy_id{ 0 }, owner, port, cruiser);
	check_scripted_fleet(*state, dcon::navy_id{ 1 }, owner, port, transport);
}

TEST_CASE_METHOD(scripted_navy_fixture, "Bad scripted naval input cannot leave partial entities", "[scripted_navy]") {
	for(auto scope : { scripted_slot::nation, scripted_slot::state, scripted_slot::pop }) {
		parsers::error_handler errors("invalid current scope");
		compile("sub_unit = { type = test_cruiser value = current } }", errors, scope);
		CHECK_FALSE(errors.accumulated_errors.empty());
	}
	for(auto input : { "THIS", "FROM", "13", "99999", "10abc", "-1", "9999999999999" }) {
		parsers::error_handler errors("invalid location");
		auto script = std::string("sub_unit = { type = test_cruiser value = ") + input + " } }";
		compile(script, errors, scripted_slot::nation);
		CHECK_FALSE(errors.accumulated_errors.empty());
	}
	{
		parsers::error_handler errors("unknown unit type");
		auto key = compile("sub_unit = { type = unknown value = current } }", errors, scripted_slot::province);
		CHECK_FALSE(errors.accumulated_errors.empty());
		if(key)
			run(key, trigger::to_generic(port));
	}
	auto current = compile("sub_unit = { type = test_cruiser value = current } }", scripted_slot::province);
	auto numeric = compile("sub_unit = { type = test_cruiser value = 10 } }", scripted_slot::nation);
	auto wrong_scope = compile("sub_unit = { type = test_cruiser value = 10 } }", scripted_slot::province);
	auto land = compile("sub_unit = { type = test_infantry value = current } }", scripted_slot::province);
	auto foreign = compile("sub_unit = { type = test_cruiser value = FROM } }",
			scripted_slot::nation, scripted_slot::empty, scripted_slot::province);
	for(int32_t invalid : { -1, 65536, 65537, 99999 }) {
		run(current, invalid);
		run(numeric, invalid);
		run(foreign, trigger::to_generic(owner), -1, invalid);
	}
	run(wrong_scope, trigger::to_generic(port));
	run(land, trigger::to_generic(port));
	state->world.province_set_nation_from_province_control(port, {});
	state->world.province_set_rebel_faction_from_province_rebel_control(port, state->world.create_rebel_faction());
	run(current, trigger::to_generic(port));
	uint16_t bad_unit[] = { effect::sub_unit_current, 0xFFFF };
	uint16_t bad_province[] = { effect::sub_unit_int | effect::sub_unit_nation_scope, trigger::payload(cruiser).value, 0xFFFF };
	uint16_t old_numeric[] = { effect::sub_unit_int, trigger::payload(cruiser).value, trigger::payload(port).value };
	effect::execute(*state, bad_unit, trigger::to_generic(port), -1, -1, 0, 0);
	effect::execute(*state, bad_province, trigger::to_generic(owner), -1, -1, 0, 0);
	effect::execute(*state, old_numeric, trigger::to_generic(owner), -1, -1, 0, 0);

	CHECK(state->world.navy_size() == 0);
	CHECK(state->world.ship_size() == 0);
	CHECK(state->world.army_size() == 0);
	CHECK(state->world.regiment_size() == 0);
	CHECK(state->world.pop_size() == 0);
	CHECK(state->world.province_naval_construction_size() == 0);
}

TEST_CASE_METHOD(scripted_navy_fixture, "Delayed provincial options retain distinct event scopes", "[scripted_navy]") {
	parsers::error_handler errors("provincial option fixture");
	std::string_view provincial = "id = 43 is_triggered_only = yes "
			"immediate = { THIS = { set_country_flag = province_immediate } } "
			"option = { name = fixture_option FROM = { set_country_flag = country_caller } "
			"owner = { sub_unit = { type = test_cruiser value = THIS } country_event = { id = 44 days = 2 } } } }";
	std::string_view national = "id = 44 is_triggered_only = yes immediate = { "
			"THIS = { set_country_flag = country_root } "
			"FROM = { set_country_flag = province_caller } "
			"sub_unit = { type = test_transport value = FROM } } }";
	parsers::token_generator provincial_tokens(provincial.data(), provincial.data() + provincial.size());
	parsers::token_generator national_tokens(national.data(), national.data() + national.size());
	parsers::scan_province_event(provincial_tokens, errors, context);
	parsers::scan_country_event(national_tokens, errors, context);
	auto key = compile("11 = { province_event = { id = 43 days = 3 } } }", errors,
			scripted_slot::nation, scripted_slot::nation);
	parsers::commit_pending_events(errors, context);
	INFO(errors.accumulated_errors);
	REQUIRE(errors.accumulated_errors.empty());
	REQUIRE(bool(key));

	auto& world = state->world;
	world.nation_resize_flag_variables(state->national_definitions.num_allocated_national_flags);
	world.nation_set_is_player_controlled(owner, true);
	state->current_date = sys::date(1);
	state->defines.alice_max_event_iterations = 4;
	run(key, trigger::to_generic(recipient), trigger::to_generic(recipient));
	REQUIRE(state->future_p_event.size() == size_t{ 1 });
	CHECK(state->future_p_event.front().p == inland);
	CHECK(state->future_p_event.front().from_slot == trigger::to_generic(recipient));
	CHECK(state->future_p_event.front().ft == event::slot_type::nation);
	event::update_future_events(*state);
	CHECK(state->pending_p_event.empty());

	state->current_date = sys::date(4);
	event::update_future_events(*state);
	REQUIRE(state->pending_p_event.size() == size_t{ 1 });
	auto has_flag = [&](dcon::nation_id nation, char const* name) {
		return world.nation_get_flag_variables(nation, context.map_of_national_flags.at(name));
	};
	CHECK(has_flag(owner, "province_immediate"));
	CHECK_FALSE(has_flag(occupier, "province_immediate"));
	CHECK_FALSE(has_flag(recipient, "country_caller"));
	CHECK(world.navy_size() == 0);

	auto pending = state->pending_p_event.front();
	event::take_option(*state, pending, 0);
	CHECK(state->pending_p_event.empty());
	CHECK(has_flag(recipient, "country_caller"));
	CHECK_FALSE(has_flag(owner, "country_caller"));
	check_scripted_fleet(*state, dcon::navy_id{ 0 }, owner, inland, cruiser);
	REQUIRE(state->future_n_event.size() == size_t{ 1 });
	CHECK(state->future_n_event.front().from_slot == trigger::to_generic(inland));
	CHECK(state->future_n_event.front().ft == event::slot_type::province);
	event::update_future_events(*state);
	CHECK(world.navy_size() == 1);

	// A later transfer changes the owner reached through FROM, but not the receiving country.
	world.province_set_nation_from_province_ownership(inland, occupier);
	state->current_date = sys::date(6);
	event::update_future_events(*state);
	CHECK(state->future_n_event.empty());
	CHECK(has_flag(owner, "country_root"));
	CHECK(has_flag(occupier, "province_caller"));
	CHECK_FALSE(has_flag(owner, "province_caller"));
	check_scripted_fleet(*state, dcon::navy_id{ 1 }, owner, inland, transport);
}

TEST_CASE("Scripted naval bytecode requires a newly compiled scenario cache", "[scripted_navy]") {
	sys::scenario_header header;
	header.count = 7;
	header.timestamp = 11;
	native_string mod_path = NATIVE("scripted naval fixture");
	// The mod path in a real cache is followed by a compressed scenario section.
	std::vector<uint8_t> file(sys::sizeof_scenario_header(header) + sys::sizeof_mod_path(mod_path) + sizeof(uint32_t));
	for(auto obsolete_version : { 184u, 185u, 186u, 187u, 188u, 189u, 190u, 191u, 192u, 193u, 194u, 195u }) {
		header.version = obsolete_version;
		sys::write_mod_path(sys::write_scenario_header(file.data(), header), mod_path);
		auto obsolete = sys::extract_mod_information(file.data(), file.size());
		CHECK(obsolete.mod_path.empty());
		CHECK(obsolete.count == 0u);
	}
	header.version = sys::scenario_file_version;
	sys::write_mod_path(sys::write_scenario_header(file.data(), header), mod_path);
	auto current = sys::extract_mod_information(file.data(), file.size());
	CHECK(current.mod_path == mod_path);
	CHECK(current.count == 7u);
	CHECK(current.timestamp == uint64_t{ 11 });
}

TEST_CASE("Consolidated format rejects standalone caches and saves in the file loaders", "[tgc_format]") {
	auto state = std::make_unique<sys::state>();
	auto suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
	auto fixture = std::filesystem::current_path() / ("alice-tgc-format-" + suffix + ".bin");
	struct fixture_cleanup {
		std::filesystem::path path;
		~fixture_cleanup() {
			std::error_code error;
			std::filesystem::remove(path, error);
		}
	} cleanup{fixture};

	// Resolve the loader's file name back into the test directory.
	// These fixtures never replace any cached scenario or campaign save.
	auto fixture_name = [&](simple_fs::directory const& directory) {
		auto base = std::filesystem::path(simple_fs::get_full_name(directory));
		auto name = fixture.lexically_relative(base);
		REQUIRE_FALSE(name.empty());
		return name.make_preferred().native();
	};
	auto write_fixture = [&](auto const& directory, auto const& name, std::vector<uint8_t> const& bytes) {
		std::ofstream out(fixture, std::ios::binary | std::ios::trunc);
		out.write(reinterpret_cast<char const*>(bytes.data()), std::streamsize(bytes.size()));
		out.close();
		REQUIRE(out.good());
		auto file = simple_fs::open_file(directory, name);
		REQUIRE(file.has_value());
		REQUIRE(simple_fs::view_contents(*file).file_size == bytes.size());
	};

	auto scenarios = simple_fs::get_or_create_scenario_directory();
	auto scenario_name = fixture_name(scenarios);
	sys::scenario_header scenario;
	std::vector<uint8_t> scenario_data(sys::sizeof_scenario_header(scenario) + 1);
	for(auto version : {184u, 185u, 187u, 190u, 191u, 192u, 193u, 194u, 195u}) {
		CAPTURE(version);
		scenario.version = version;
		sys::write_scenario_header(scenario_data.data(), scenario);
		write_fixture(scenarios, scenario_name, scenario_data);
		CHECK_FALSE(sys::try_read_scenario_file(*state, scenario_name));
		CHECK_FALSE(sys::try_read_scenario_and_save_file(*state, scenario_name));
		CHECK_FALSE(sys::try_read_scenario_as_save_file(*state, scenario_name));
	}

	auto saves = simple_fs::get_or_create_save_game_directory(state->mod_save_dir);
	auto save_name = fixture_name(saves);
	sys::save_header save;
	std::vector<uint8_t> save_data(sys::sizeof_save_header(save) + 1);
	for(auto version : {45u, 46u}) {
		CAPTURE(version);
		save.version = version;
		sys::write_save_header(save_data.data(), save);
		write_fixture(saves, save_name, save_data);
		CHECK_FALSE(sys::try_read_save_file(*state, save_name, false));
		CHECK_FALSE(sys::try_read_save_file(*state, save_name, true));
	}
}

TEST_CASE_METHOD(scripted_navy_fixture, "An inland scripted fleet keeps its location without a sea route", "[scripted_navy]") {
	auto key = compile("sub_unit = { type = test_cruiser value = 11 } }", scripted_slot::nation);
	run(key, trigger::to_generic(recipient));
	auto navy = dcon::navy_id{ 0 };
	check_scripted_fleet(*state, navy, recipient, inland, cruiser);
	CHECK(state->world.navy_get_outside_naval_range_since(navy) == sys::date{});
	CHECK_FALSE(military::will_recieve_attrition(*state, navy));
	CHECK(command::can_move_navy(*state, recipient, navy, sea).empty());
	military::eject_ships(*state, inland);
	CHECK(state->world.navy_get_location_from_navy_location(navy) == inland);
	CHECK(state->world.navy_get_path(navy).size() == 0);
	military::update_naval_supply_points(*state);
	CHECK(military::naval_supply_points_used(*state, recipient) == 3);
}

TEST_CASE_METHOD(scripted_navy_fixture, "Scripted naval grants initialize range and persist attrition state", "[scripted_navy]") {
	state->current_date = sys::date(18);
	auto& world = state->world;
	auto war = world.create_war();
	world.war_participant_set_is_attacker(world.force_create_war_participant(war, recipient), true);
	world.force_create_war_participant(war, owner);
	world.force_create_province_adjacency(port, inland, sea);
	auto ocean_key = compile("sub_unit = { type = test_cruiser value = 12 } }", scripted_slot::nation);
	run(ocean_key, trigger::to_generic(recipient));
	for(auto province : { sea, port, inland }) {
		auto scheduled = world.province_get_nation_routes_to_be_updated(province);
		REQUIRE(scheduled.size() == uint32_t{ 1 });
		CHECK(scheduled.at(0) == owner);
	}

	// Verify the land destinations separately from the sea-triggered invalidation.
	auto land_key = compile("sub_unit = { type = test_cruiser value = 10 } "
			"sub_unit = { type = test_cruiser value = 11 } }", scripted_slot::nation);
	run(land_key, trigger::to_generic(recipient));
	auto ocean_fleet = dcon::navy_id{ 0 };
	check_scripted_fleet(*state, ocean_fleet, recipient, sea, cruiser);
	check_scripted_fleet(*state, dcon::navy_id{ 1 }, recipient, port, cruiser);
	check_scripted_fleet(*state, dcon::navy_id{ 2 }, recipient, inland, cruiser);
	CHECK(world.navy_get_outside_naval_range_since(ocean_fleet) == state->current_date);
	CHECK(world.navy_get_outside_naval_range_since(dcon::navy_id{ 1 }) == sys::date{});
	CHECK(world.navy_get_outside_naval_range_since(dcon::navy_id{ 2 }) == sys::date{});
	CHECK(military::will_recieve_attrition(*state, ocean_fleet));
	CHECK_FALSE(military::will_recieve_attrition(*state, dcon::navy_id{ 1 }));
	CHECK_FALSE(military::will_recieve_attrition(*state, dcon::navy_id{ 2 }));

	auto ship = (*world.navy_get_navy_membership(ocean_fleet).begin()).get_ship();
	CHECK(ship.get_days_low_supply() == uint8_t{ 0 });
	ai::delete_bad_ships(*state);
	CHECK(world.ship_size() == 3);
	CHECK(world.navy_size() == 3);
	ship.set_days_low_supply(uint8_t{ 4 });

	auto restored = std::make_unique<sys::state>();
	std::vector<uint8_t> scenario(sys::sizeof_scenario_section(*state).total_size);
	auto scenario_end = sys::write_scenario_section(scenario.data(), *state);
	REQUIRE(scenario_end == scenario.data() + scenario.size());
	REQUIRE(sys::read_scenario_section(scenario.data(), scenario_end, *restored) == scenario_end);
	std::vector<uint8_t> save(sys::sizeof_save_section(*state));
	auto end = sys::write_save_section(save.data(), *state);
	REQUIRE(end == save.data() + save.size());
	REQUIRE(sys::read_save_section(save.data(), end, *restored) == end);
	CHECK(restored->world.navy_get_outside_naval_range_since(ocean_fleet) == sys::date(18));
	CHECK(restored->world.ship_get_days_low_supply(ship.id) == uint8_t{ 4 });
}

TEST_CASE_METHOD(scripted_navy_fixture, "Scripted naval grants persist and enter naval supply totals", "[scripted_navy]") {
	auto key = compile("sub_unit = { type = test_cruiser value = 10 } "
			"sub_unit = { type = test_transport value = 10 } }", scripted_slot::nation);
	run(key, trigger::to_generic(occupier));
	auto fleets = state->world.nation_get_navy_control(occupier);
	CHECK(fleets.end() - fleets.begin() == 2);
	military::update_naval_supply_points(*state);
	CHECK(military::naval_supply_points_used(*state, occupier) == 4);
	CHECK(military::naval_supply_points_used(*state, owner) == 0);

	auto national = state->world.create_national_event();
	state->world.national_event_get_options(national)[0].effect = key;
	state->pending_n_event.push_back(event::pending_human_n_event{ 1, 2, trigger::to_generic(recipient), -1,
		sys::date(1), national, recipient, event::slot_type::nation, event::slot_type::nation });
	auto provincial = state->world.create_provincial_event();
	state->world.provincial_event_set_immediate_effect(provincial,
			compile("sub_unit = { type = test_transport value = current } }", scripted_slot::province));
	state->future_p_event.push_back(event::pending_human_p_event{ 1, 2, trigger::to_generic(recipient), sys::date(3),
		provincial, inland, event::slot_type::nation });

	auto restored = std::make_unique<sys::state>();
	std::vector<uint8_t> scenario(sys::sizeof_scenario_section(*state).total_size);
	auto scenario_end = sys::write_scenario_section(scenario.data(), *state);
	REQUIRE(scenario_end == scenario.data() + scenario.size());
	REQUIRE(sys::read_scenario_section(scenario.data(), scenario_end, *restored) == scenario_end);
	std::vector<uint8_t> save(sys::sizeof_save_section(*state));
	auto save_end = sys::write_save_section(save.data(), *state);
	REQUIRE(save_end == save.data() + save.size());
	REQUIRE(sys::read_save_section(save.data(), save_end, *restored) == save_end);
	check_scripted_fleet(*restored, dcon::navy_id{ 0 }, occupier, port, cruiser);
	check_scripted_fleet(*restored, dcon::navy_id{ 1 }, occupier, port, transport);
	military::update_naval_supply_points(*restored);
	CHECK(military::naval_supply_points_used(*restored, occupier) == 4);

	// A full load rebuilds this unsaved array before it dispatches the saved events.
	restored->world.nation_resize_modifier_values(sys::national_mod_offsets::count);
	REQUIRE(restored->pending_n_event.size() == size_t{ 1 });
	auto pending = restored->pending_n_event.front();
	CHECK(pending.e == national);
	event::take_option(*restored, pending, 0);
	CHECK(restored->pending_n_event.empty());
	check_scripted_fleet(*restored, dcon::navy_id{ 2 }, recipient, port, cruiser);
	check_scripted_fleet(*restored, dcon::navy_id{ 3 }, recipient, port, transport);

	REQUIRE(restored->future_p_event.size() == size_t{ 1 });
	CHECK(restored->future_p_event.front().e == provincial);
	CHECK(restored->future_p_event.front().p == inland);
	restored->current_date = sys::date(3);
	restored->defines.alice_max_event_iterations = 4;
	event::update_future_events(*restored);
	CHECK(restored->future_p_event.empty());
	check_scripted_fleet(*restored, dcon::navy_id{ 4 }, owner, inland, transport);
}

TEST_CASE("Scripted naval tooltips name the unit and destination without claiming a construction cost", "[scripted_navy]") {
	auto state = std::make_unique<sys::state>();
	add_root(state->common_fs, NATIVE_M(PROJECT_ROOT));
	for(auto locale : { "en-US", "it-IT", "ko-SK", "zh-CN" }) {
		CAPTURE(locale);
		state->reset_locale_pool();
		state->load_locale_strings(locale);
		REQUIRE(state->key_is_localized("scripted_naval_unit"));
		text::substitution_map substitutions;
		text::add_to_substitution_map(substitutions, text::variable_type::unit, std::string_view("ExampleShip"));
		text::add_to_substitution_map(substitutions, text::variable_type::where, std::string_view("ExamplePort"));
		auto label = text::resolve_string_substitution(*state, "scripted_naval_unit", substitutions);
		CHECK(label.find("ExampleShip") != std::string::npos);
		CHECK(label.find("ExamplePort") != std::string::npos);
		CHECK(label.find("$AMOUNT$") == std::string::npos);
		CHECK(label.find("$TIME$") == std::string::npos);
	}
}


namespace {

dcon::invention_id parse_attrition_invention(scripted_navy_fixture& fixture, std::string_view input) {
	auto& world = fixture.state->world;
	auto invention = world.create_invention();
	parsers::error_handler errors("national naval attrition fixture");
	parsers::token_generator generator(input.data(), input.data() + input.size());
	parsers::read_pending_invention(invention, generator, errors, fixture.context);
	INFO(errors.accumulated_errors);
	REQUIRE(errors.accumulated_errors.empty());
	world.nation_resize_active_inventions(world.invention_size());
	auto units = uint32_t(fixture.state->military_definitions.unit_base_definitions.size());
	world.invention_resize_activate_unit(units);
	world.nation_resize_unit_stats(units);
	world.invention_resize_increase_building(economy::max_building_types);
	world.nation_resize_unlocked_commodities(world.commodity_size());
	return invention;
}

}

TEST_CASE_METHOD(scripted_navy_fixture, "National research scales geographic attrition for the fleet controller", "[national_naval_attrition]") {
	auto& world = state->world;
	state->current_date = sys::date(1);
	state->defines.alice_army_sea_transport_attrition = 5.0f;
	std::array<dcon::invention_id, 4> inventions;
	for(auto& invention : inventions) {
		invention = parse_attrition_invention(*this, "effect = { naval_attrition = -0.10 } }");
	}
	auto key = compile("sub_unit = { type = test_cruiser value = 12 } }", scripted_slot::nation);
	run(key, trigger::to_generic(recipient));
	run(key, trigger::to_generic(occupier));
	auto fleet = dcon::navy_id{ 0 };
	auto other_fleet = dcon::navy_id{ 1 };
	auto ship = (*world.navy_get_navy_membership(fleet).begin()).get_ship();
	auto army = world.create_army();
	world.army_set_controller_from_army_control(army, recipient);
	constexpr auto offset = sys::national_mod_offsets::naval_attrition;

	auto check_loss = [&](float monthly) {
		ship.set_strength(1.0f);
		CHECK(military::attrition_amount(*state, fleet) == Approx(monthly));
		military::apply_daily_attrition(*state);
		CHECK(ship.get_strength() == Approx(1.0f - monthly / float(sys::month_approx_days)));
		CHECK(military::relative_monthly_attrition_amount(*state, army, sea) == Approx(0.05f));
	};
	check_loss(0.01f);
	for(size_t i = 0; i < inventions.size(); ++i) {
		culture::apply_invention(*state, recipient, inventions[i]);
		float modifier = -0.10f * float(i + 1);
		CHECK(world.nation_get_modifier_values(recipient, offset) == Approx(modifier));
		check_loss(0.01f * (1.0f + modifier));
		CHECK(military::attrition_amount(*state, other_fleet) == Approx(0.01f));
	}
	state->current_date = sys::date(1 + 2 * sys::month_approx_days);
	check_loss(0.03f);
	culture::remove_invention(*state, recipient, inventions.back());
	sys::update_single_nation_modifiers(*state, recipient);
	CHECK(world.nation_get_modifier_values(recipient, offset) == Approx(-0.30f));
	check_loss(0.035f);
	world.nation_set_modifier_values(recipient, offset, 0.5f);
	check_loss(0.075f);

	auto restored = std::make_unique<sys::state>();
	std::vector<uint8_t> scenario(sys::sizeof_scenario_section(*state).total_size);
	auto scenario_end = sys::write_scenario_section(scenario.data(), *state);
	REQUIRE(sys::read_scenario_section(scenario.data(), scenario_end, *restored) == scenario_end);
	std::vector<uint8_t> save(sys::sizeof_save_section(*state));
	auto save_end = sys::write_save_section(save.data(), *state);
	REQUIRE(sys::read_save_section(save.data(), save_end, *restored) == save_end);
	restored->world.nation_resize_modifier_values(sys::national_mod_offsets::count);
	sys::update_single_nation_modifiers(*restored, recipient);
	CHECK(restored->world.nation_get_modifier_values(recipient, offset) == Approx(-0.30f));
	CHECK(military::attrition_amount(*restored, fleet) == Approx(0.035f));
}

TEST_CASE_METHOD(scripted_navy_fixture, "Geographic protection preserves supply damage, guard rules and strength scaling", "[national_naval_attrition]") {
	auto& world = state->world;
	state->current_date = sys::date(5);
	state->defines.naval_low_supply_damage_days_delay = 1;
	state->defines.naval_low_supply_damage_min_str = 0.0f;
	state->defines.naval_low_supply_damage_per_day = 0.5f;
	state->defines.naval_low_supply_damage_supply_status = 0.75f;
	world.nation_set_naval_supply_points(recipient, 10);
	auto fuel = world.create_commodity();
	context.map_of_commodity_names.emplace("fuel", fuel);
	auto invention = parse_attrition_invention(*this,
		"effect = { naval_attrition = -0.30 test_cruiser = { supply_cost = { fuel = 1 } } } }");
	state->military_definitions.unit_base_definitions[cruiser].has_max_strength = true;
	state->military_definitions.unit_base_definitions[cruiser].max_strength = 156.0f;
	culture::apply_invention(*state, recipient, invention);
	auto key = compile("sub_unit = { type = test_cruiser value = 12 } sub_unit = { type = test_transport value = 12 } }", scripted_slot::nation);
	run(key, trigger::to_generic(recipient));
	auto fleet = dcon::navy_id{ 0 };
	auto other_fleet = dcon::navy_id{ 1 };
	auto ship = (*world.navy_get_navy_membership(fleet).begin()).get_ship();
	auto standard = (*world.navy_get_navy_membership(other_fleet).begin()).get_ship();
	world.navy_resize_unit_supply_commodity_float_buffer_2(world.unit_supply_commodity_size());
	world.navy_resize_unit_build_commodity_float_buffer_2(world.unit_build_commodity_size());
	ship.set_last_required_supply_percent_base_cost(1.0f);
	logistics::update_unit_commodity_satisfaction(*state, fleet);
	logistics::update_unit_commodity_satisfaction(*state, other_fleet);
	CHECK(ship.get_supply_satisfaction() == 0.0f);
	CHECK(standard.get_supply_satisfaction() == 1.0f);

	constexpr float shortage = 0.005f;
	float geography = 0.007f / float(sys::month_approx_days);
	auto check_loss = [&](float daily) {
		ship.set_strength(1.0f);
		CHECK(military::attrition_amount(*state, fleet) == Approx(daily * float(sys::month_approx_days)));
		military::apply_daily_attrition(*state);
		CHECK(ship.get_strength() == Approx(1.0f - daily));
	};
	check_loss(geography + shortage);
	CHECK(standard.get_strength() == Approx(1.0f - geography));
	CHECK(ship.get_strength() * military::unit_max_strength(*state, recipient, cruiser) == Approx(156.0f * (1.0f - geography - shortage)));

	for(float modifier : { -1.0f, -1.25f }) {
		world.nation_set_modifier_values(recipient, sys::national_mod_offsets::naval_attrition, modifier);
		check_loss(shortage);
	}
	CHECK(military::will_recieve_attrition(*state, fleet));

	world.nation_set_modifier_values(recipient, sys::national_mod_offsets::naval_attrition, -0.30f);
	world.province_set_nation_from_province_control(port, recipient);
	world.force_create_province_adjacency(port, sea, dcon::province_id{});
	military::update_navies_outside_range(*state);
	CHECK(world.navy_get_outside_naval_range_since(fleet) == sys::date{});
	check_loss(shortage);
	world.navy_set_location_from_navy_location(fleet, port);
	military::update_navies_outside_range(*state);
	CHECK(world.navy_get_outside_naval_range_since(fleet) == sys::date{});
	check_loss(shortage);

	world.force_create_navy_battle_participation(fleet, world.create_naval_battle());
	check_loss(0.0f);

	// A separate coastal destination is reachable from the port but is not protected by an accessible coast.
	auto coastal_sea = world.create_province();
	auto port_link = world.get_province_adjacency_by_province_pair(port, sea);
	auto sea_link = world.force_create_province_adjacency(sea, coastal_sea, dcon::province_id{});
	world.force_create_province_adjacency(coastal_sea, unowned, dcon::province_id{});
	world.province_adjacency_set_distance(port_link, 10.0f);
	world.province_adjacency_set_distance(sea_link, 10.0f);
	world.province_resize_modifier_values(sys::provincial_mod_offsets::count);
	world.province_set_building_level(port, scripted_naval_base, 1);
	world.navy_set_location_from_navy_location(other_fleet, coastal_sea);
	auto range = province::naval_range_distance(*state, port, coastal_sea, recipient);
	REQUIRE(range.is_reachable);
	REQUIRE(range.distance > 0.0f);
	state->defines.supply_range = range.distance * 0.75f;
	military::update_navies_outside_range(*state);
	CHECK(world.navy_get_outside_naval_range_since(other_fleet) == state->current_date);
	CHECK(military::attrition_amount(*state, other_fleet) == Approx(0.007f));
	world.nation_set_modifier_values(recipient, sys::national_mod_offsets::supply_range, 0.5f);
	military::update_navies_outside_range(*state);
	CHECK(world.navy_get_outside_naval_range_since(other_fleet) == sys::date{});
	CHECK(military::attrition_amount(*state, other_fleet) == 0.0f);
}
