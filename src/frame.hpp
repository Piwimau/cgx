#ifndef CGX_FRAME_HPP
#define CGX_FRAME_HPP

#include <cmath>
#include "cgx/types.hpp"
#include "cgx/vec3.hpp"

namespace cgx {

/** @brief An orthonormal basis. */
struct Frame {

    /** @brief The tangent. */
    Vec3 tangent;

    /** @brief The bitangent. */
    Vec3 bitangent;

    /** @brief The normal. */
    Vec3 normal;

    /**
     * @brief Constructs a frame facing a specified direction.
     *
     * @param[in] normal The normal (normalized).
     * @param[in] wo     The direction the frame should face (normalized).
     * @return A frame facing the specified direction.
     */
    static constexpr Frame facing(const Vec3& normal, const Vec3& wo) noexcept {
        Vec3 n = (normal.dot(wo) < 0.0F) ? -normal : normal;
        f32 sign = std::copysign(1.0F, n.z);
        f32 a = -1.0F / (sign + n.z);
        f32 b = n.x * n.y * a;
        return {
            .tangent = {
                .x = 1.0F + sign * n.x * n.x * a,
                .y = sign * b,
                .z = -sign * n.x
            },
            .bitangent = {
                .x = b,
                .y = sign + n.y * n.y * a,
                .z = -n.y
            },
            .normal = n
        };
    }

    /**
     * @brief Transforms a vector from world space to local space.
     *
     * @param[in] v The vector in world space.
     * @return The vector in local space.
     */
    constexpr Vec3 to_local(const Vec3& v) const noexcept {
        return {
            .x = v.dot(tangent),
            .y = v.dot(bitangent),
            .z = v.dot(normal)
        };
    }

    /**
     * @brief Transforms a vector from local space to world space.
     *
     * @param[in] v The vector in local space.
     * @return The vector in world space.
     */
    constexpr Vec3 to_world(const Vec3& v) const noexcept {
        return tangent * v.x + bitangent * v.y + normal * v.z;
    }

};

}

#endif
