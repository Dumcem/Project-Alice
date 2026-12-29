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
