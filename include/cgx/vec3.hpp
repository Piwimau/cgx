#ifndef CGX_VEC3_HPP
#define CGX_VEC3_HPP

#include <algorithm>
#include <cassert>
#include <cmath>
#include <optional>
#include "cgx/types.hpp"

namespace cgx {

/** @brief A three-dimensional vector. */
struct Vec3 {

    /** @brief The x-component. */
    f32 x;

    /** @brief The y-component. */
    f32 y;

    /** @brief The z-component. */
    f32 z;

    /**
     * @brief Constructs a vector with all components set to a specified value.
     *
     * @param[in] value The value for all components.
     * @return A vector with all components set to the specified value.
     */
    static constexpr Vec3 splat(f32 value) noexcept {
        return { .x = value, .y = value, .z = value };
    }

    /**
     * @brief Linearly interpolates between two vectors.
     *
     * @param[in] lhs The vector at `t = 0.0F`.
     * @param[in] rhs The vector at `t = 1.0F`.
     * @param[in] t   The interpolation factor in the range `[0.0F, 1.0F]`.
     * @return The interpolated vector.
     */
    static constexpr Vec3 lerp(
        const Vec3& lhs,
        const Vec3& rhs,
        f32 t
    ) noexcept {
        return lhs * (1.0F - t) + rhs * t;
    }

    /**
     * @brief Linearly interpolates between two vectors.
     *
     * @param[in] lhs The vector at `t = 0.0F`.
     * @param[in] rhs The vector at `t = 1.0F`.
     * @param[in] t   The interpolation factors in the range `[0.0F, 1.0F]`.
     * @return The interpolated vector.
     */
    static constexpr Vec3 lerp(
        const Vec3& lhs,
        const Vec3& rhs,
        const Vec3& t
    ) noexcept {
        return lhs * (Vec3::splat(1.0F) - t) + rhs * t;
    }

    /**
     * @brief Adds a vector to this vector (component-wise).
     *
     * @param[in] rhs The vector to add.
     * @return A reference to this vector.
     */
    constexpr Vec3& operator+=(const Vec3& rhs) noexcept {
        x += rhs.x;
        y += rhs.y;
        z += rhs.z;
        return *this;
    }

    /**
     * @brief Adds two vectors (component-wise).
     *
     * @param[in] lhs The vector to add to.
     * @param[in] rhs The vector to add.
     * @return The sum of the two vectors.
     */
    friend constexpr Vec3 operator+(Vec3 lhs, const Vec3& rhs) noexcept {
        lhs += rhs;
        return lhs;
    }

    /**
     * @brief Subtracts a vector from this vector (component-wise).
     *
     * @param[in] rhs The vector to subtract.
     * @return A reference to this vector.
     */
    constexpr Vec3& operator-=(const Vec3& rhs) noexcept {
        x -= rhs.x;
        y -= rhs.y;
        z -= rhs.z;
        return *this;
    }

    /**
     * @brief Subtracts two vectors (component-wise).
     *
     * @param[in] lhs The vector to subtract from.
     * @param[in] rhs The vector to subtract.
     * @return The difference between the two vectors.
     */
    friend constexpr Vec3 operator-(Vec3 lhs, const Vec3& rhs) noexcept {
        lhs -= rhs;
        return lhs;
    }

    /**
     * @brief Negates this vector (component-wise).
     *
     * @return The negation of this vector.
     */
    constexpr Vec3 operator-() const noexcept {
        return { .x = -x, .y = -y, .z = -z };
    }

    /**
     * @brief Multiplies this vector by a scalar (component-wise).
     *
     * @param[in] rhs The scalar to multiply by.
     * @return A reference to this vector.
     */
    constexpr Vec3& operator*=(f32 rhs) noexcept {
        x *= rhs;
        y *= rhs;
        z *= rhs;
        return *this;
    }

    /**
     * @brief Multiplies a vector by a scalar (component-wise).
     *
     * @param[in] lhs The vector to scale.
     * @param[in] rhs The scalar to multiply by.
     * @return The scaled vector.
     */
    friend constexpr Vec3 operator*(Vec3 lhs, f32 rhs) noexcept {
        lhs *= rhs;
        return lhs;
    }

    /**
     * @brief Multiplies a vector by a scalar (component-wise).
     *
     * @param[in] lhs The scalar to multiply by.
     * @param[in] rhs The vector to scale.
     * @return The scaled vector.
     */
    friend constexpr Vec3 operator*(f32 lhs, Vec3 rhs) noexcept {
        rhs *= lhs;
        return rhs;
    }

    /**
     * @brief Multiplies this vector by another vector (component-wise).
     *
     * @param[in] rhs The vector to multiply by.
     * @return A reference to this vector.
     */
    constexpr Vec3& operator*=(const Vec3& rhs) noexcept {
        x *= rhs.x;
        y *= rhs.y;
        z *= rhs.z;
        return *this;
    }

    /**
     * @brief Multiplies two vectors (component-wise).
     *
     * @param[in] lhs The vector to scale.
     * @param[in] rhs The vector to multiply by.
     * @return The product of the two vectors.
     */
    friend constexpr Vec3 operator*(Vec3 lhs, const Vec3& rhs) noexcept {
        lhs *= rhs;
        return lhs;
    }

    /**
     * @brief Returns a component of this vector.
     *
     * @param[in] axis The axis of the component.
     * @return The component of this vector.
     *
     * @warning The behavior is undefined if `axis` is less than zero or greater
     * than or equal to three.
     */
    constexpr f32 operator[](isize axis) const noexcept {
        assert((axis >= 0) && (axis < 3));
        if (axis == 0) {
            return x;
        }
        return (axis == 1) ? y : z;
    }

    /**
     * @brief Returns a component of this vector.
     *
     * @param[in] axis The axis of the component.
     * @return The component of this vector.
     *
     * @warning The behavior is undefined if `axis` is less than zero or greater
     * than or equal to three.
     */
    constexpr f32& operator[](isize axis) noexcept {
        assert((axis >= 0) && (axis < 3));
        if (axis == 0) {
            return x;
        }
        return (axis == 1) ? y : z;
    }

    /**
     * @brief Returns the dot product of this vector and another vector.
     *
     * @param[in] rhs The other vector.
     * @return The dot product of this vector and the other vector.
     */
    constexpr f32 dot(const Vec3& rhs) const noexcept {
        return x * rhs.x + y * rhs.y + z * rhs.z;
    }

    /**
     * @brief Returns the cross product of this vector and another vector.
     *
     * @param[in] rhs The other vector.
     * @return The cross product of this vector and the other vector.
     */
    constexpr Vec3 cross(const Vec3& rhs) const noexcept {
        return {
            .x = y * rhs.z - z * rhs.y,
            .y = z * rhs.x - x * rhs.z,
            .z = x * rhs.y - y * rhs.x
        };
    }

    /**
     * @brief Returns the euclidean norm of this vector.
     *
     * @return The euclidean norm of this vector.
     */
    constexpr f32 norm() const noexcept {
        return std::sqrt(dot(*this));
    }

    /**
     * @brief Returns the squared euclidean norm of this vector.
     *
     * @return The squared euclidean norm of this vector.
     */
    constexpr f32 norm_squared() const noexcept {
        return dot(*this);
    }

    /**
     * @brief Returns the angle between this vector and another vector (in
     * radians).
     *
     * @param[in] rhs The other vector.
     * @return The angle between this vector and the other vector.
     */
    constexpr f32 angle(const Vec3& rhs) const noexcept {
        return std::acos(dot(rhs) / (norm() * rhs.norm()));
    }

    /**
     * @brief Returns the normalized vector of this vector.
     *
     * @return The normalized vector of this vector.
     */
    constexpr Vec3 normalize() const noexcept {
        return *this * (1.0F / norm());
    }

    /**
     * @brief Returns the reflection of this vector around a surface normal.
     *
     * @param[in] normal The surface normal to reflect around.
     * @return The reflected vector.
     */
    constexpr Vec3 reflect(const Vec3& normal) const noexcept {
        return 2.0F * normal * normal.dot(*this) - *this;
    }

    /**
     * @brief Returns the refraction of this vector through a surface with a
     * specified normal and refractive index ratio using Snell's law.
     *
     * @param[in] normal The surface normal to refract through.
     * @param[in] eta    The ratio of the incident and transmitted refractive
     *                   indices.
     * @return The refracted vector, or `std::nullopt` if total internal
     * reflection occurs.
     */
    constexpr std::optional<Vec3> refract(
        const Vec3& normal,
        f32 eta
    ) const noexcept {
        f32 cosThetaI = -normal.dot(*this);
        f32 sin2ThetaI = eta * eta * (1.0F - cosThetaI * cosThetaI);
        if (sin2ThetaI > 1.0F) {
            return std::nullopt;
        }
        f32 cosThetaT = std::sqrt(1.0F - sin2ThetaI);
        return eta * *this + (eta * cosThetaI - cosThetaT) * normal;
    }

    /**
     * @brief Returns the minimum component of this vector.
     *
     * @return The minimum component of this vector.
     */
    constexpr f32 min() const noexcept {
        return std::min({ x, y, z });
    }

    /**
     * @brief Returns the minimum of this vector and another vector
     * (component-wise).
     *
     * @param[in] rhs The other vector.
     * @return The minimum of this vector and another vector.
     */
    constexpr Vec3 min(const Vec3& rhs) const noexcept {
        return {
            .x = std::min(x, rhs.x),
            .y = std::min(y, rhs.y),
            .z = std::min(z, rhs.z)
        };
    }

    /**
     * @brief Returns the maximum component of this vector.
     *
     * @return The maximum component of this vector.
     */
    constexpr f32 max() const noexcept {
        return std::max({ x, y, z });
    }

    /**
     * @brief Returns the maximum of this vector and another vector
     * (component-wise).
     *
     * @param[in] rhs The other vector.
     * @return The maximum of this vector and another vector.
     */
    constexpr Vec3 max(const Vec3& rhs) const noexcept {
        return {
            .x = std::max(x, rhs.x),
            .y = std::max(y, rhs.y),
            .z = std::max(z, rhs.z)
        };
    }

    /**
     * @brief Clamps the components of this vector to a specified range.
     *
     * @param[in] min The minimum value.
     * @param[in] max The maximum value (inclusive).
     * @return The clamped vector.
     */
    constexpr Vec3 clamp(f32 min, f32 max) const noexcept {
        return {
            .x = std::clamp(x, min, max),
            .y = std::clamp(y, min, max),
            .z = std::clamp(z, min, max)
        };
    }

    /**
     * @brief Clamps the components of this vector to a specified range.
     *
     * @param[in] min The minimum values.
     * @param[in] max The maximum values (inclusive).
     * @return The clamped vector.
     */
    constexpr Vec3 clamp(const Vec3& min, const Vec3& max) const noexcept {
        return {
            .x = std::clamp(x, min.x, max.x),
            .y = std::clamp(y, min.y, max.y),
            .z = std::clamp(z, min.z, max.z)
        };
    }

    /**
     * @brief Returns the reciprocal of this vector (component-wise).
     *
     * @return The reciprocal of this vector.
     */
    constexpr Vec3 reciprocal() const noexcept {
        return { .x = 1.0F / x, .y = 1.0F / y, .z = 1.0F / z };
    }

};

}

#endif
