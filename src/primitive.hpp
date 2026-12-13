#ifndef CGX_PRIMITIVE_HPP
#define CGX_PRIMITIVE_HPP

#include <cmath>
#include <optional>
#include <utility>
#include "bounds.hpp"
#include "cgx/sphere.hpp"
#include "cgx/types.hpp"
#include "cgx/util.hpp"
#include "cgx/vec3.hpp"
#include "frame.hpp"
#include "ray.hpp"

namespace cgx {

/** @brief A kind of a primitive. */
enum class PrimitiveKind {

    /** @brief Indicates that a primitive is a sphere. */
    SPHERE

};

/** @brief A reference to a primitive. */
struct PrimitiveRef {

    /** @brief The kind of the primitive. */
    PrimitiveKind kind;

    /** @brief The index of the primitive. */
    isize index;

    /**
     * @brief Determines whether two references to primitives are equal.
     *
     * @param[in] lhs The first reference to a primitive.
     * @param[in] rhs The second reference to a primitive.
     * @return `true` if the two references to primitives are equal, `false`
     * otherwise.
     */
    friend constexpr bool operator==(
        const PrimitiveRef& lhs,
        const PrimitiveRef& rhs
    ) noexcept = default;

};

/** @brief An intersection between a ray and a primitive. */
struct Hit {

    /** @brief The primitive that was hit. */
    PrimitiveRef primitive;

    /** @brief The index of the material of the primitive. */
    isize materialIndex;

    /** @brief The distance to the intersection point. */
    f32 t;

    /** @brief The intersection point. */
    Vec3 point;

    /** @brief The normal at the intersection. */
    Vec3 normal;

};

/** @brief A sampled direction towards a primitive. */
struct DirectionSample {

    /** @brief The sampled direction (normalized). */
    Vec3 direction;

    /** @brief The probability density of the direction (per solid angle). */
    f32 pdf;

};

/**
 * @brief Returns a bounding box for a sphere.
 *
 * @param[in] sphere The sphere.
 * @return A bounding box for the sphere.
 */
constexpr Bounds make_bounds(const Sphere& sphere) noexcept {
    Vec3 extent = Vec3::splat(sphere.radius);
    return { .min = sphere.center - extent, .max = sphere.center + extent };
}

/**
 * @brief Intersects a ray with a sphere.
 *
 * @param[in] sphere The sphere to test for intersection.
 * @param[in] ray    The ray to test for intersection.
 * @param[in] tMin   The minimum distance along the ray's direction.
 * @param[in] tMax   The maximum distance along the ray's direction.
 * @return The distance to the closest intersection, or `std::nullopt` if no
 * intersection is found.
 *
 * @warning The behavior is undefined if the ray's direction vector is not
 * normalized, or if `tMin` is greater than `tMax`.
 */
constexpr std::optional<f32> intersect(
    const Sphere& sphere,
    const Ray& ray,
    f32 tMin,
    f32 tMax
) noexcept {
    assert(std::abs(ray.direction.norm_squared() - 1.0F) < 0.001F);
    assert(tMin <= tMax);
    f32 radiusSquared = sphere.radius * sphere.radius;
    Vec3 f = ray.origin - sphere.center;
    f32 b = -f.dot(ray.direction);
    Vec3 l = f + ray.direction * b;
    f32 discriminant = radiusSquared - l.norm_squared();
    if (discriminant < 0.0F) {
        return std::nullopt;
    }
    f32 root = std::sqrt(discriminant);
    f32 q = b + std::copysign(root, b);
    if (q == 0.0F) {
        return std::nullopt;
    }
    f32 fNorm = f.norm();
    f32 c = (fNorm - sphere.radius) * (fNorm + sphere.radius);
    f32 t0 = c / q;
    f32 t1 = q;
    if (t0 > t1) {
        std::swap(t0, t1);
    }
    if ((t0 >= tMin) && (t0 <= tMax)) {
        return t0;
    }
    if ((t1 >= tMin) && (t1 <= tMax)) {
        return t1;
    }
    return std::nullopt;
}

/**
 * @brief Returns an intersection between a ray and a sphere.
 *
 * @param[in] sphere    The intersected sphere.
 * @param[in] primitive The intersected primitive.
 * @param[in] ray       The ray.
 * @param[in] t         The distance to the intersection.
 * @return An intersection between the ray and the sphere.
 */
constexpr Hit make_hit(
    const Sphere& sphere,
    const PrimitiveRef& primitive,
    const Ray& ray,
    f32 t
) noexcept {
    Vec3 co = ray.origin - sphere.center;
    Vec3 normal = (co + t * ray.direction).normalize();
    return {
        .primitive = primitive,
        .materialIndex = sphere.materialIndex,
        .t = t,
        .point = sphere.center + sphere.radius * normal,
        .normal = normal
    };
}

/**
 * @brief Returns `1 - cos(theta)` for the half-angle `theta` of the cone of
 * directions from a point towards a sphere.
 *
 * @param[in] sphere The sphere.
 * @param[in] point  The point.
 * @return The versine of the half-angle, or `std::nullopt` if the point is not
 * outside of the sphere.
 */
constexpr std::optional<f32> cone_versine(
    const Sphere& sphere,
    const Vec3& point
) noexcept {
    f32 sin2Theta = sphere.radius * sphere.radius
        / (sphere.center - point).norm_squared();
    if (sin2Theta >= 1.0F) {
        return std::nullopt;
    }
    return sin2Theta / (1.0F + std::sqrt(1.0F - sin2Theta));
}

/**
 * @brief Samples a direction from a point towards a sphere.
 *
 * @param[in] sphere The sphere.
 * @param[in] point  The point.
 * @param[in] u1     A uniform random number in `[0.0F, 1.0F)`.
 * @param[in] u2     A uniform random number in `[0.0F, 1.0F)`.
 * @return The sampled direction (uniform over the visible cone), or
 * `std::nullopt` if the point is not outside of the sphere.
 */
constexpr std::optional<DirectionSample> sample_direction(
    const Sphere& sphere,
    const Vec3& point,
    f32 u1,
    f32 u2
) noexcept {
    std::optional<f32> versineMax = cone_versine(sphere, point);
    if (!versineMax) {
        return std::nullopt;
    }
    Vec3 axis = (sphere.center - point).normalize();
    f32 versine = u1 * *versineMax;
    f32 sinTheta = std::sqrt(versine * (2.0F - versine));
    f32 phi = 2.0F * PI * u2;
    return DirectionSample {
        .direction = Frame::facing(axis, axis)
            .to_world(
                {
                    .x = sinTheta * std::cos(phi),
                    .y = sinTheta * std::sin(phi),
                    .z = 1.0F - versine
                }
            ),
        .pdf = 1.0F / (2.0F * PI * *versineMax)
    };
}

/**
 * @brief Returns the probability density with which `sample_direction()` would
 * have sampled the direction of a ray that hit a sphere.
 *
 * @param[in] sphere The sphere.
 * @param[in] ray    The ray.
 * @param[in] hit    The intersection between the ray and the sphere.
 * @return The probability density (per solid angle).
 */
constexpr f32 direction_pdf(
    const Sphere& sphere,
    const Ray& ray,
    [[maybe_unused]] const Hit& hit
) noexcept {
    std::optional<f32> versineMax = cone_versine(sphere, ray.origin);
    return versineMax ? 1.0F / (2.0F * PI * *versineMax) : 0.0F;
}

}

#endif
