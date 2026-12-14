#pragma once

#include "system_state.hpp"
#include "events.hpp"

namespace event {

// A mod can opt in using existing event data. Other engines use the ordinary
// localized second choice. Only an explicit UI confirmation ends a session.
inline bool offers_campaign_end(sys::state const& state, dcon::national_event_id id) {
	return id && state.to_string_view(state.world.national_event_get_options(id)[1].name) == "alice_offer_end_game";
}

inline bool offers_campaign_end(sys::state const& state, dcon::free_national_event_id id) {
	return id && state.to_string_view(state.world.free_national_event_get_options(id)[1].name) == "alice_offer_end_game";
}

// Automatic recaps saved in single player must not reappear on a host or client.
// Keep the authoritative pending entry for the ordinary first-option timeout.
inline bool show_free_national_event(sys::state const& state, dcon::free_national_event_id id) {
	return state.network_mode == sys::network_mode_type::single_player || !offers_campaign_end(state, id);
}

inline bool test_global_flag(sys::state const& state, dcon::global_flag_id id) {
	auto const& names = state.national_definitions.global_flag_variable_names;
	if(id && size_t(id.index()) < names.size() && state.to_string_view(names[id]) == "alice_single_player")
		return state.network_mode == sys::network_mode_type::single_player;
	return state.national_definitions.is_global_flag_variable_set(id);
}

template<class Pending>
bool offer_expired(sys::state const& state, Pending const& pending) {
	return int32_t(state.current_date.to_raw_value()) - int32_t(pending.date.to_raw_value())
			>= int32_t(state.defines.alice_event_taken_auto_days);
}

template<class Pending>
bool national_event_expired(sys::state const& state, Pending const& pending) {
	if(offers_campaign_end(state, pending.e))
		return offer_expired(state, pending);
	return pending.date + int32_t(state.defines.alice_event_taken_auto_days) <= state.current_date;
}

} // namespace event
