#include "parsers_declarations.hpp"
#include "economy.hpp"
#include "demographics.hpp"

namespace economy {
void update_land_ownership(sys::state& state);
}

TEST_CASE("A builder flag is not an exclusive economic role", "[economic_roles]") {
	building_tests::sites f(1);
	auto& s = *f.state;
	parsers::scenario_building_context context{ s };
	parsers::error_handler err{ "role fixture" };
	auto builder = [&](std::string name, bool enabled = true) {
		auto id = s.world.create_pop_type();
		context.map_of_poptypes.insert_or_assign(name, id);
		parsers::poptype_context inner{context, id};
		std::string_view input = enabled ? "can_build = yes" : "can_build = no";
		parsers::token_generator gen(input.data(), input.data() + input.size());
		parsers::parse_poptype_file(gen, err, inner);
		return id;
	};
	auto resolve = [&](std::string_view input) {
		parsers::production_context production{context};
		parsers::token_generator gen(input.data(), input.data() + input.size());
		parsers::parse_production_types_file(gen, err, production);
		parsers::resolve_capitalist_role(production, err);
		REQUIRE(err.accumulated_errors.empty());
		return s.culture_definitions.capitalists;
	};
	SECTION("TGC and reversed TGC order") {
		bool reverse = GENERATE(false, true);
		if(reverse) builder("post_revolt_bureau");
		auto capital = builder("capitalists");
		if(!reverse) builder("post_revolt_bureau");
		CHECK(resolve("factory_template = { owner = { poptype = capitalists } type = factory }") == capital);
		CHECK(context.builder_candidates.size() == 2u);
		f.reload();
		CHECK(f.state->culture_definitions.capitalists == capital);
	}
	SECTION("A single custom builder needs no hardcoded name") {
		builder("capitalists", false);
		auto custom = builder("merchants");
		CHECK(resolve("") == custom);
	}
	SECTION("A declared custom owner takes precedence over a conventional name") {
		auto custom = builder("owners");
		builder("capitalists");
		CHECK(resolve("mill = { type = factory owner = { poptype = owners } }") == custom);
	}
	SECTION("Ambiguous candidates use a stable tie break with a warning") {
		builder("zeta");
		auto first = builder("alpha");
		CHECK(resolve("") == first);
		CHECK_FALSE(err.accumulated_warnings.empty());
	}
	SECTION("No eligible builder") {
		builder("capitalists", false);
		CHECK_FALSE(bool(resolve("")));
		CHECK_FALSE(err.accumulated_warnings.empty());
	}
	SECTION("Land weights use the selected role only") {
		auto capital = builder("capitalists");
		auto bureau = builder("post_revolt_bureau");
		REQUIRE(resolve("") == capital);
		auto& w = s.world;
		s.culture_definitions.farmers = w.create_pop_type();
		s.culture_definitions.laborers = w.create_pop_type();
		s.culture_definitions.slaves = w.create_pop_type();
		s.culture_definitions.aristocrat = w.create_pop_type();
		w.state_instance_resize_demographics(demographics::size(s));
		auto si = w.province_get_state_membership(f.land[0]);
		w.state_instance_set_demographics(si, demographics::to_key(s, capital), 2.f);
		w.state_instance_set_demographics(si, demographics::to_key(s, bureau), 10.f);
		w.state_instance_set_demographics(si, demographics::to_key(s, s.culture_definitions.farmers), 1000.f);
		economy::update_land_ownership(s);
		CHECK(std::abs(w.province_get_capitalists_share(f.land[0]) - 420.f / 1441.f) < 0.00001f);
	}
}
