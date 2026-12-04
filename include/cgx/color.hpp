#ifndef CGX_COLOR_HPP
#define CGX_COLOR_HPP

#include <algorithm>
#include <cmath>
#include "cgx/types.hpp"

namespace cgx {

/** @brief A color in the RGB color format. */
struct Color {

    /** @brief The red component. */
    f32 r;

    /** @brief The green component. */
    f32 g;

    /** @brief The blue component. */
    f32 b;

    /**
     * @brief Constructs a color with all components set to a specified value.
     *
     * @param[in] value The value for all components.
     * @return A color with all components set to the specified value.
     */
    static constexpr Color splat(f32 value) noexcept {
        return { .r = value, .g = value, .b = value };
    }

    /**
     * @brief Linearly interpolates between two colors.
     *
     * @param[in] lhs The color at `t = 0.0F`.
     * @param[in] rhs The color at `t = 1.0F`.
     * @param[in] t   The interpolation factor in the range `[0.0F, 1.0F]`.
     * @return The interpolated color.
     */
    static constexpr Color lerp(
        const Color& lhs,
        const Color& rhs,
        f32 t
    ) noexcept {
        return lhs * (1.0F - t) + rhs * t;
    }

    /**
     * @brief Linearly interpolates between two colors.
     *
     * @param[in] lhs The color at `t = 0.0F`.
     * @param[in] rhs The color at `t = 1.0F`.
     * @param[in] t   The interpolation factors in the range `[0.0F, 1.0F]`.
     * @return The interpolated color.
     */
    static constexpr Color lerp(
        const Color& lhs,
        const Color& rhs,
        const Color& t
    ) noexcept {
        return lhs * (Color::splat(1.0F) - t) + rhs * t;
    }

    /**
     * @brief Adds a color to this color (component-wise).
     *
     * @param[in] rhs The color to add.
     * @return A reference to this color.
     */
    constexpr Color& operator+=(const Color& rhs) noexcept {
        r += rhs.r;
        g += rhs.g;
        b += rhs.b;
        return *this;
    }

    /**
     * @brief Adds two colors (component-wise).
     *
     * @param[in] lhs The color to add to.
     * @param[in] rhs The color to add.
     * @return The sum of the two colors.
     */
    friend constexpr Color operator+(Color lhs, const Color& rhs) noexcept {
        lhs += rhs;
        return lhs;
    }

    /**
     * @brief Subtracts a color from this color (component-wise).
     *
     * @param[in] rhs The color to subtract.
     * @return A reference to this color.
     */
    constexpr Color& operator-=(const Color& rhs) noexcept {
        r -= rhs.r;
        g -= rhs.g;
        b -= rhs.b;
        return *this;
    }

    /**
     * @brief Subtracts a color from another (component-wise).
     *
     * @param[in] lhs The color to subtract from.
     * @param[in] rhs The color to subtract.
     * @return The difference of the two colors.
     */
    friend constexpr Color operator-(Color lhs, const Color& rhs) noexcept {
        lhs -= rhs;
        return lhs;
    }

    /**
     * @brief Multiplies this color by a scalar (component-wise).
     *
     * @param[in] rhs The scalar to multiply by.
     * @return A reference to this color.
     */
    constexpr Color& operator*=(f32 rhs) noexcept {
        r *= rhs;
        g *= rhs;
        b *= rhs;
        return *this;
    }

    /**
     * @brief Multiplies a color by a scalar (component-wise).
     *
     * @param[in] lhs The color to scale.
     * @param[in] rhs The scalar to multiply by.
     * @return The scaled color.
     */
    friend constexpr Color operator*(Color lhs, f32 rhs) noexcept {
        lhs *= rhs;
        return lhs;
    }

    /**
     * @brief Multiplies a color by a scalar (component-wise).
     *
     * @param[in] lhs The scalar to multiply by.
     * @param[in] rhs The color to scale.
     * @return The scaled color.
     */
    friend constexpr Color operator*(f32 lhs, Color rhs) noexcept {
        rhs *= lhs;
        return rhs;
    }

    /**
     * @brief Multiplies this color by another color (component-wise).
     *
     * @param[in] rhs The color to multiply by.
     * @return A reference to this color.
     */
    constexpr Color& operator*=(const Color& rhs) noexcept {
        r *= rhs.r;
        g *= rhs.g;
        b *= rhs.b;
        return *this;
    }

    /**
     * @brief Multiplies two colors (component-wise).
     *
     * @param[in] lhs The first color.
     * @param[in] rhs The second color.
     * @return The product of the two colors.
     */
    friend constexpr Color operator*(Color lhs, const Color& rhs) noexcept {
        lhs *= rhs;
        return lhs;
    }

    /**
     * @brief Returns the minimum component of this color.
     *
     * @return The minimum component of this color.
     */
    constexpr f32 min() const noexcept {
        return std::min({ r, g, b });
    }

    /**
     * @brief Returns the minimum of this color and another color
     * (component-wise).
     *
     * @param[in] rhs The other color.
     * @return The minimum of this color and the other color.
     */
    constexpr Color min(const Color& rhs) const noexcept {
        return {
            .r = std::min(r, rhs.r),
            .g = std::min(g, rhs.g),
            .b = std::min(b, rhs.b)
        };
    }

    /**
     * @brief Returns the maximum component of this color.
     *
     * @return The maximum component of this color.
     */
    constexpr f32 max() const noexcept {
        return std::max({ r, g, b });
    }

    /**
     * @brief Returns the maximum of this color and another color
     * (component-wise).
     *
     * @param[in] rhs The other color.
     * @return The maximum of this color and the other color.
     */
    constexpr Color max(const Color& rhs) const noexcept {
        return {
            .r = std::max(r, rhs.r),
            .g = std::max(g, rhs.g),
            .b = std::max(b, rhs.b)
        };
    }

    /**
     * @brief Clamps the components of this color to a specified range.
     *
     * @param[in] min The minimum value.
     * @param[in] max The maximum value (inclusive).
     * @return The clamped color.
     */
    constexpr Color clamp(f32 min, f32 max) const noexcept {
        return {
            .r = std::clamp(r, min, max),
            .g = std::clamp(g, min, max),
            .b = std::clamp(b, min, max)
        };
    }

    /**
     * @brief Clamps the components of this color to a specified range.
     *
     * @param[in] min The minimum values.
     * @param[in] max The maximum values (inclusive).
     * @return The clamped color.
     */
    constexpr Color clamp(const Color& min, const Color& max) const noexcept {
        return {
            .r = std::clamp(r, min.r, max.r),
            .g = std::clamp(g, min.g, max.g),
            .b = std::clamp(b, min.b, max.b)
        };
    }

    /**
     * @brief Converts a linear color value to sRGB.
     *
     * @param[in] linear The linear color value.
     * @return The sRGB color value.
     */
    static constexpr f32 to_srgb(f32 linear) noexcept {
        return (linear <= 0.0031308F)
            ? 12.92F * linear
            : 1.055F * std::pow(linear, 1.0F / 2.4F) - 0.055F;
    }

    /**
     * @brief Converts this color to the sRGB color space.
     *
     * @return The color in the sRGB color space.
     *
     * @note This function assumes that this color is in the linear color space.
     */
    constexpr Color to_srgb() const noexcept {
        return { .r = to_srgb(r), .g = to_srgb(g), .b = to_srgb(b) };
    }

    /**
     * @brief Converts an sRGB color value to linear.
     *
     * @param[in] srgb The sRGB color value.
     * @return The linear color value.
     */
    static constexpr f32 to_linear(f32 srgb) noexcept {
        return (srgb <= 0.04045F)
            ? srgb / 12.92F
            : std::pow((srgb + 0.055F) / 1.055F, 2.4F);
    }

    /**
     * @brief Converts this color to the linear color space.
     *
     * @return The color in the linear color space.
     *
     * @note This function assumes that this color is in the sRGB color space.
     */
    constexpr Color to_linear() const noexcept {
        return { .r = to_linear(r), .g = to_linear(g), .b = to_linear(b) };
    }

};

}

#endif
