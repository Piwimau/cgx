#ifndef CGX_QUAT_HPP
#define CGX_QUAT_HPP

#include <cmath>
#include "cgx/mat3.hpp"
#include "cgx/types.hpp"
#include "cgx/vec3.hpp"

namespace cgx {

/** @brief A quaternion. */
struct Quat {

    /** @brief The x-component. */
    f32 x;

    /** @brief The y-component. */
    f32 y;

    /** @brief The z-component. */
    f32 z;

    /** @brief The w-component. */
    f32 w;

    /**
     * @brief Constructs an identity quaternion.
     *
     * @return An identity quaternion.
     */
    static constexpr Quat identity() noexcept {
        return { .x = 0, .y = 0, .z = 0, .w = 1 };
    }

    /**
     * @brief Constructs a quaternion from an axis and angle of rotation.
     *
     * @param[in] axis  The axis of rotation (normalized).
     * @param[in] angle The angle of rotation (in radians).
     * @return A quaternion representing the rotation around the axis with the
     * specified angle.
     */
    static constexpr Quat from_axis_angle(
        const Vec3& axis,
        f32 angle
    ) noexcept {
        f32 halfAngle = angle * 0.5F;
        Vec3 v = axis * std::sin(halfAngle);
        return { .x = v.x, .y = v.y, .z = v.z, .w = std::cos(halfAngle) };
    }

    /**
     * @brief Constructs a quaternion from a 3x3 rotation matrix.
     *
     * @param[in] m The rotation matrix.
     * @return A quaternion representing the rotation described by the matrix.
     */
    static constexpr Quat from_mat3(const Mat3& m) noexcept {
        f32 trace = m.trace();
        if (trace >= 0.0F) {
            f32 s = std::sqrt(trace + 1.0F) * 2.0F;
            return {
                .x = (m[2][1] - m[1][2]) / s,
                .y = (m[0][2] - m[2][0]) / s,
                .z = (m[1][0] - m[0][1]) / s,
                .w = 0.25F * s
            };
        }
        if ((m[0][0] >= m[1][1]) && (m[0][0] >= m[2][2])) {
            f32 s = std::sqrt(1.0F + m[0][0] - m[1][1] - m[2][2]) * 2.0F;
            return {
                .x = 0.25F * s,
                .y = (m[0][1] + m[1][0]) / s,
                .z = (m[0][2] + m[2][0]) / s,
                .w = (m[2][1] - m[1][2]) / s
            };
        }
        if (m[1][1] >= m[2][2]) {
            f32 s = std::sqrt(1.0F + m[1][1] - m[0][0] - m[2][2]) * 2.0F;
            return {
                .x = (m[0][1] + m[1][0]) / s,
                .y = 0.25F * s,
                .z = (m[1][2] + m[2][1]) / s,
                .w = (m[0][2] - m[2][0]) / s
            };
        }
        f32 s = std::sqrt(1.0F + m[2][2] - m[0][0] - m[1][1]) * 2.0F;
        return {
            .x = (m[0][2] + m[2][0]) / s,
            .y = (m[1][2] + m[2][1]) / s,
            .z = 0.25F * s,
            .w = (m[1][0] - m[0][1]) / s
        };
    }

    /**
     * @brief Adds a quaternion to this quaternion (component-wise).
     *
     * @param[in] rhs The quaternion to add.
     * @return A reference to this quaternion.
     */
    constexpr Quat& operator+=(const Quat& rhs) noexcept {
        x += rhs.x;
        y += rhs.y;
        z += rhs.z;
        w += rhs.w;
        return *this;
    }

    /**
     * @brief Adds two quaternions (component-wise).
     *
     * @param[in] lhs The quaternion to add to.
     * @param[in] rhs The quaternion to add.
     * @return The sum of the two quaternions.
     */
    friend constexpr Quat operator+(Quat lhs, const Quat& rhs) noexcept {
        lhs += rhs;
        return lhs;
    }

    /**
     * @brief Subtracts a quaternion from this quaternion (component-wise).
     *
     * @param[in] rhs The quaternion to subtract.
     * @return A reference to this quaternion.
     */
    constexpr Quat& operator-=(const Quat& rhs) noexcept {
        x -= rhs.x;
        y -= rhs.y;
        z -= rhs.z;
        w -= rhs.w;
        return *this;
    }

    /**
     * @brief Subtracts two quaternions (component-wise).
     *
     * @param[in] lhs The quaternion to subtract from.
     * @param[in] rhs The quaternion to subtract.
     * @return The difference of the two quaternions.
     */
    friend constexpr Quat operator-(Quat lhs, const Quat& rhs) noexcept {
        lhs -= rhs;
        return lhs;
    }

    /**
     * @brief Multiplies this quaternion by a scalar (component-wise).
     *
     * @param[in] rhs The scalar to multiply by.
     * @return A reference to this quaternion.
     */
    constexpr Quat& operator*=(f32 rhs) noexcept {
        x *= rhs;
        y *= rhs;
        z *= rhs;
        w *= rhs;
        return *this;
    }

    /**
     * @brief Multiplies a quaternion by a scalar (component-wise).
     *
     * @param[in] lhs The quaternion to scale.
     * @param[in] rhs The scalar to multiply by.
     * @return The scaled quaternion.
     */
    friend constexpr Quat operator*(Quat lhs, f32 rhs) noexcept {
        lhs *= rhs;
        return lhs;
    }

    /**
     * @brief Multiplies a quaternion by a scalar (component-wise).
     *
     * @param[in] lhs The scalar to multiply by.
     * @param[in] rhs The quaternion to scale.
     * @return The scaled quaternion.
     */
    friend constexpr Quat operator*(f32 lhs, Quat rhs) noexcept {
        rhs *= lhs;
        return rhs;
    }

    /**
     * @brief Multiplies this quaternion by another quaternion.
     *
     * @param[in] rhs The quaternion to multiply by.
     * @return A reference to this quaternion.
     *
     * @note This is the standard multiplication of two quaternions (also known
     * as the Hamilton product), not a component-wise one. Similar to matrix
     * multiplication, the order is reversed (i.e., the rotation of `rhs` is
     * applied first, followed by the rotation of `*this`).
     */
    constexpr Quat& operator*=(const Quat& rhs) noexcept {
        Vec3 v0 = imag();
        Vec3 v1 = rhs.imag();
        f32 w0 = w;
        f32 w1 = rhs.w;
        Vec3 v = w0 * v1 + w1 * v0 + v0.cross(v1);
        x = v.x;
        y = v.y;
        z = v.z;
        w = w0 * w1 - v0.dot(v1);
        return *this;
    }

    /**
     * @brief Multiplies two quaternions.
     *
     * @param[in] lhs The quaternion to multiply.
     * @param[in] rhs The quaternion to multiply by.
     * @return The product of the two quaternions.
     *
     * @note This is the standard multiplication of two quaternions (also known
     * as the Hamilton product), not a component-wise one. Similar to matrix
     * multiplication, the order is reversed (i.e., the rotation of `rhs` is
     * applied first, followed by the rotation of `lhs`).
     */
    friend constexpr Quat operator*(Quat lhs, const Quat& rhs) noexcept {
        lhs *= rhs;
        return lhs;
    }

    /**
     * @brief Returns the real part of this quaternion.
     *
     * @return The real part of this quaternion.
     */
    constexpr f32 real() const noexcept {
        return w;
    }

    /**
     * @brief Returns the imaginary part of this quaternion.
     *
     * @return The imaginary part of this quaternion.
     */
    constexpr Vec3 imag() const noexcept {
        return { .x = x, .y = y, .z = z };
    }

    /**
     * @brief Returns the rotation angle of this quaternion.
     *
     * @return The rotation angle of this quaternion.
     */
    constexpr f32 angle() const noexcept {
        return 2.0F * std::atan2(imag().norm(), w);
    }

    /**
     * @brief Returns the rotation axis of this quaternion.
     *
     * @return The rotation axis of this quaternion.
     */
    constexpr Vec3 axis() const noexcept {
        return imag().normalize();
    }

    /**
     * @brief Returns the dot product of this quaternion and another quaternion.
     *
     * @param[in] rhs The other quaternion.
     * @return The dot product of this quaternion and the other quaternion.
     */
    constexpr f32 dot(const Quat& rhs) const noexcept {
        return x * rhs.x + y * rhs.y + z * rhs.z + w * rhs.w;
    }

    /**
     * @brief Returns the norm of this quaternion.
     *
     * @return The norm of this quaternion.
     */
    constexpr f32 norm() const noexcept {
        return std::sqrt(dot(*this));
    }

    /**
     * @brief Returns the squared norm of this quaternion.
     *
     * @return The squared norm of this quaternion.
     */
    constexpr f32 norm_squared() const noexcept {
        return dot(*this);
    }

    /**
     * @brief Returns the normalized quaternion of this quaternion.
     *
     * @return The normalized quaternion of this quaternion.
     */
    constexpr Quat normalize() const noexcept {
        return *this * (1.0F / norm());
    }

    /**
     * @brief Returns the conjugate of this quaternion.
     *
     * @return The conjugate of this quaternion.
     */
    constexpr Quat conjugate() const noexcept {
        return { .x = -x, .y = -y, .z = -z, .w = w };
    }

    /**
     * @brief Returns the inverse of this quaternion.
     *
     * @return The inverse of this quaternion.
     */
    constexpr Quat inverse() const noexcept {
        Quat conj = conjugate();
        f32 invNormSquared = 1.0F / norm_squared();
        return {
            .x = conj.x * invNormSquared,
            .y = conj.y * invNormSquared,
            .z = conj.z * invNormSquared,
            .w = conj.w * invNormSquared
        };
    }

    /**
     * @brief Rotates a vector by this quaternion.
     *
     * @param[in] v The vector to rotate.
     * @return The rotated vector.
     */
    constexpr Vec3 rotate(const Vec3& v) const noexcept {
        Vec3 u = imag();
        Vec3 rotated = v * (w * w - u.dot(u)) + 2.0F * u * u.dot(v)
            + 2.0F * w * u.cross(v);
        return rotated * (1.0F / norm_squared());
    }

    /**
     * @brief Converts this quaternion to a 3x3 rotation matrix.
     *
     * @return The rotation matrix corresponding to this quaternion.
     */
    constexpr Mat3 to_mat3() const noexcept {
        f32 xx = x * x;
        f32 yy = y * y;
        f32 zz = z * z;
        f32 xy = x * y;
        f32 xz = x * z;
        f32 yz = y * z;
        f32 wx = w * x;
        f32 wy = w * y;
        f32 wz = w * z;
        f32 s = 2.0F / norm_squared();
        return {
            1.0F - s * (yy + zz), s * (xy - wz), s * (xz + wy),
            s * (xy + wz), 1.0F - s * (xx + zz), s * (yz - wx),
            s * (xz - wy), s * (yz + wx), 1.0F - s * (xx + yy)
        };
    }

    /**
     * @brief Linearly interpolates between two quaternions.
     *
     * @param[in] lhs The quaternion at `t = 0.0F`.
     * @param[in] rhs The quaternion at `t = 1.0F`.
     * @param[in] t   The interpolation factor in the range `[0.0F, 1.0F]`.
     * @return The interpolated quaternion.
     */
    static constexpr Quat lerp(
        const Quat& lhs,
        const Quat& rhs,
        f32 t
    ) noexcept {
        Quat nl = lhs.normalize();
        Quat nr = rhs.normalize();
        Quat result = {
            .x = nl.x * (1.0F - t) + nr.x * t,
            .y = nl.y * (1.0F - t) + nr.y * t,
            .z = nl.z * (1.0F - t) + nr.z * t,
            .w = nl.w * (1.0F - t) + nr.w * t
        };
        return result.normalize();
    }

    /**
     * @brief Spherically interpolates between two quaternions.
     *
     * @param[in] lhs The quaternion at `t = 0.0F`.
     * @param[in] rhs The quaternion at `t = 1.0F`.
     * @param[in] t   The interpolation factor in the range `[0.0F, 1.0F]`.
     * @return The interpolated quaternion.
     */
    static constexpr Quat slerp(
        const Quat& lhs,
        const Quat& rhs,
        f32 t
    ) noexcept {
        Quat nl = lhs.normalize();
        Quat nr = rhs.normalize();
        f32 cosTheta = nl.dot(nr);
        if (std::abs(cosTheta) >= 1.0F) {
            return nl;
        }
        Quat temp = nr;
        if (cosTheta < 0.0F) {
            cosTheta = -cosTheta;
            temp = { -nr.x, -nr.y, -nr.z, -nr.w };
        }
        f32 sinTheta = std::sqrt(1.0F - cosTheta * cosTheta);
        if (sinTheta < 0.001F) {
            return lerp(nl, temp, t);
        }
        f32 theta = std::acos(cosTheta);
        f32 wl = std::sin((1.0F - t) * theta) / sinTheta;
        f32 wr = std::sin(t * theta) / sinTheta;
        return {
            .x = nl.x * wl + temp.x * wr,
            .y = nl.y * wl + temp.y * wr,
            .z = nl.z * wl + temp.z * wr,
            .w = nl.w * wl + temp.w * wr
        };
    }

};

}

#endif
