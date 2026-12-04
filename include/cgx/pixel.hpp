#ifndef CGX_PIXEL_HPP
#define CGX_PIXEL_HPP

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

};

}

#endif
