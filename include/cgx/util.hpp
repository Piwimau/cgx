#ifndef CGX_UTIL_HPP
#define CGX_UTIL_HPP

#include <limits>
#include <numbers>
#include "cgx/types.hpp"

namespace cgx {

/** @brief The value of pi. */
constexpr inline f32 PI = std::numbers::pi_v<f32>;

/** @brief The value of infinity. */
constexpr inline f32 INF = std::numeric_limits<f32>::infinity();

/**
 * @brief Converts an angle from degrees to radians.
 *
 * @param[in] degrees The angle in degrees.
 * @return The angle in radians.
 */
constexpr f32 radians(f32 degrees) noexcept {
    return degrees * PI / 180.0F;
}

/**
 * @brief Converts an angle from radians to degrees.
 *
 * @param[in] radians The angle in radians.
 * @return The angle in degrees.
 */
constexpr f32 degrees(f32 radians) noexcept {
    return radians * 180.0F / PI;
}

}

#endif
