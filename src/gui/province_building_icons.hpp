#pragma once
#include <cstdint>
#include <string_view>

namespace ui::building_icons {
enum class kind { unknown, bank, university };

// Numbered slots have opposite meanings in different layouts. Prefer the
// declared sprite. Accept a custom sprite only on an explicitly named slot.
constexpr kind identify(std::string_view slot, std::string_view sprite) noexcept {
	if(sprite.empty() || (slot != "build_icon3" && slot != "build_icon4"
			&& slot != "build_icon_bank" && slot != "build_icon_university"))
		return kind::unknown;
	if(sprite == "gfx_province_bank_strip")
		return kind::bank;
	if(sprite == "gfx_province_university_strip")
		return kind::university;
	if(slot == "build_icon_bank")
		return kind::bank;
	if(slot == "build_icon_university")
		return kind::university;
	return kind::unknown;
}

constexpr uint8_t level_frame(uint8_t level, uint8_t frames) noexcept {
	return !frames ? 0 : level < frames ? level : uint8_t(frames - 1);
}
} // namespace ui::building_icons
