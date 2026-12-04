#ifndef CGX_BOUNDS_HPP
#define CGX_BOUNDS_HPP

#include "cgx/util.hpp"
#include "cgx/vec3.hpp"

namespace cgx {

/** @brief A bounding box. */
struct Bounds {

    /** @brief The minimum coordinates of this bounding box. */
    Vec3 min;

    /** @brief The maximum coordinates of this bounding box. */
    Vec3 max;

    /**
     * @brief Constructs an empty bounding box.
     *
     * @return An empty bounding box.
     */
    static constexpr Bounds empty() noexcept {
        return { .min = Vec3::splat(INF), .max = Vec3::splat(-INF) };
    }

    /**
     * @brief Constructs a bounding box enclosing a point.
     *
     * @param[in] point The point.
     * @return A bounding box enclosing the point.
     */
    static constexpr Bounds from_point(const Vec3& point) noexcept {
        return { .min = point, .max = point };
    }

    /**
     * @brief Merges this bounding box with another one.
     *
     * @param[in] rhs The other bounding box.
     * @return The merged bounding box.
     */
    constexpr Bounds merge_with(const Bounds& rhs) const noexcept {
        return { .min = min.min(rhs.min), .max = max.max(rhs.max) };
    }

    /**
     * @brief Returns the centroid of this bounding box.
     *
     * @return The centroid of this bounding box.
     */
    constexpr Vec3 centroid() const noexcept {
        return (min + max) * 0.5F;
    }

    /**
     * @brief Returns the extent of this bounding box.
     *
     * @return The extent of this bounding box.
     */
    constexpr Vec3 extent() const noexcept {
        return max - min;
    }

    /**
     * @brief Returns the surface area of this bounding box.
     *
     * @return The surface area of this bounding box.
     */
    constexpr f32 area() const noexcept {
        const auto& [w, h, d] = extent();
        return 2.0F * (w * h + w * d + h * d);
    }

};

}

#endif
