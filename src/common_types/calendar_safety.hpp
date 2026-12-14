#pragma once

#include <limits>
#include "date_interface.hpp"

namespace sys {

inline constexpr auto last_calendar_date = date{std::numeric_limits<date::value_base_t>::max() - 1};

// A finite modifier lasts through its expiry day. The last valid date can
// stand for any later expiry without changing a playable day's effects.
constexpr date modifier_expiration(date today, int32_t duration) noexcept {
	const auto expiry = int64_t(today.to_raw_value()) + (duration > 0 ? duration : 0);
	if(expiry >= last_calendar_date.to_raw_value())
		return last_calendar_date;
	return date{date::value_base_t(expiry > 0 ? expiry - 1 : 0)};
}

// Checked arithmetic for advancing or explicitly adjusting the calendar.
constexpr bool try_shift_calendar_date(date& current, int32_t days) noexcept {
	const auto shifted = int64_t(current.to_raw_value()) + days;
	if(!current || shifted < 1 || shifted > last_calendar_date.to_raw_value())
		return false;
	current = date{date::value_base_t(shifted - 1)};
	return true;
}

inline bool calendar_capacity_stop(date current, absolute_time_point start, absolute_time_point end) {
	return !current || (current == last_calendar_date && is_playable_date(current, start, end));
}

enum class calendar_step { playable, configured_end, capacity_stop };

inline calendar_step advance_calendar_day(date& current, absolute_time_point start, absolute_time_point end) {
	if(calendar_capacity_stop(current, start, end))
		return calendar_step::capacity_stop;
	if(!is_playable_date(current, start, end))
		return calendar_step::configured_end;

	try_shift_calendar_date(current, 1);
	// At an ordinary end date, keep the old displayed date and skip that day's tick.
	return is_playable_date(current, start, end) ? calendar_step::playable : calendar_step::configured_end;
}

} // namespace sys
