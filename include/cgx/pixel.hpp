#ifndef CGX_PIXEL_HPP
#define CGX_PIXEL_HPP

#include <cmath>
#include "cgx/color.hpp"
#include "cgx/types.hpp"

namespace cgx {

/** @brief A pixel in the RGB color format. */
struct Pixel {

    /** @brief The red component. */
    u8 r;

    /** @brief The green component. */
    u8 g;

    /** @brief The blue component. */
    u8 b;

    /**
     * @brief Constructs a pixel with all components set to a specified value.
     *
     * @param[in] value The value for all components.
     * @return A pixel with all components set to the specified value.
     */
    static constexpr Pixel splat(u8 value) noexcept {
        return { .r = value, .g = value, .b = value };
    }

    /**
     * @brief Constructs a pixel from a color.
     *
     * @param[in] color The color.
     * @return A pixel that corresponds to the color.
     *
     * @note This function assumes that the components of `color` are between
     * `0.0F` and `1.0F` (inclusive).
     */
    static constexpr Pixel from_color(const Color& color) noexcept {
        auto f = [](f32 c) {
            return static_cast<u8>(std::lround(c * 255.0F));
        };
        return { .r = f(color.r), .g = f(color.g), .b = f(color.b) };
    }

};

}

#endif
