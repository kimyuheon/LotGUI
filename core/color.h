#pragma once

#include <cmath>
#include <cstdint>

namespace lotui {

struct Color {
    float red{0.0F};
    float green{0.0F};
    float blue{0.0F};
    float alpha{1.0F};
};

// Color holds linear values: the renderer draws into an sRGB target, which
// encodes them back to display values. Write display (sRGB) colors through
// colorFromSrgb so they show as written.

// One display sRGB channel (0..1) to linear.
inline float srgbToLinear(float srgb) noexcept {
    return srgb <= 0.04045F ? srgb / 12.92F
        : std::pow((srgb + 0.055F) / 1.055F, 2.4F);
}

// Convert a display sRGB color to linear values for an sRGB render target.
inline Color colorFromSrgb(std::uint32_t rgb, float alpha = 1.0F) noexcept {
    const auto channel = [](std::uint32_t value) noexcept {
        return srgbToLinear(static_cast<float>(value & 0xffu) / 255.0F);
    };
    return {channel(rgb >> 16), channel(rgb >> 8), channel(rgb), alpha};
}

// Same, from display channels 0..1. Alpha is coverage and stays as given.
inline Color srgbColor(float red, float green, float blue, float alpha = 1.0F) noexcept {
    return {srgbToLinear(red), srgbToLinear(green), srgbToLinear(blue), alpha};
}

} // namespace lotui
