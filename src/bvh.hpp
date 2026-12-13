#ifndef CGX_BVH_HPP
#define CGX_BVH_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <optional>
#include <ranges>
#include <span>
#include <utility>
#include <vector>
#include "bounds.hpp"
#include "cgx/scene.hpp"
#include "cgx/types.hpp"
#include "cgx/util.hpp"
#include "primitive.hpp"
#include "ray.hpp"

namespace cgx {

/** @brief A bounding volume hierarchy. */
class Bvh final {
private:

    /**
     * @brief A primitive with precomputed information used while building a
     * bounding volume hierarchy.
     */
    struct Item {

        /** @brief The primitive. */
        PrimitiveRef primitive;

        /** @brief The bounding box of the primitive. */
        Bounds bounds;

        /** @brief The centroid of the primitive. */
        Vec3 centroid;

    };

    /** @brief A node in a bounding volume hierarchy. */
    struct Node {

        /** @brief The bounding box enclosing everything inside this node. */
        Bounds bounds;

        /**
         * @brief The index of the right child if this node is an inner node, or
         * the index of the first primitive for leaf nodes.
         */
        isize rightOrFirst;

        /**
         * @brief The number of enclosed primitives if this node is a leaf node,
         * or zero for inner nodes.
         */
        isize count;

    };

    /** @brief A plane for splitting primitives. */
    struct Split {

        /** @brief The axis the plane is orthogonal to. */
        isize axis;

        /** @brief The minimum centroid coordinate along the axis. */
        f32 origin;

        /** @brief The factor for mapping centroid coordinates to bins. */
        f32 scale;

        /** @brief The index of the first bin on the right side of the plane. */
        isize bin;

        /** @brief The estimated surface area cost of this split. */
        f32 cost;

    };

    /** @brief A bin for accumulating primitives. */
    struct Bin {

        /** @brief The bounding box enclosing the primitives. */
        Bounds bounds = Bounds::empty();

        /** @brief The number of enclosed primitives. */
        isize count = 0;

    };

    /** @brief An entry in the traversal stack. */
    struct Entry {

        /** @brief The index of the node in the bounding volume hierarchy. */
        isize index;

        /** @brief The distance to the closest intersection. */
        f32 tNear;

    };

    /** @brief The number of bins used to evaluate splits. */
    static constexpr isize BINS = 16;

    /**
     * @brief The maximum number of primitives in a leaf node for which the
     * surface area heuristic may still decide not to split.
     */
    static constexpr isize MAX_LEAF_SIZE = 4;

    /** @brief The capacity of the traversal stack. */
    static constexpr isize MAX_STACK_SIZE = 64;

    /** @brief The relative cost of traversing an inner node. */
    static constexpr f32 TRAVERSAL_COST = 1.0F;

    /** @brief The relative cost of intersecting a primitive. */
    static constexpr f32 INTERSECT_COST = 1.0F;

    /** @brief A sentinel indicating that a ray missed a bounding box. */
    static constexpr f32 MISS = INF;

    /** @brief The nodes of this bounding volume hierarchy. */
    std::vector<Node> _nodes;

    /** @brief The primitives referenced by this bounding volume hierarchy. */
    std::vector<PrimitiveRef> _primitives;

    /** @brief The spheres of this bounding volume hierarchy. */
    std::vector<Sphere> _spheres;

    /** @brief The emissive primitives of this bounding volume hierarchy. */
    std::vector<PrimitiveRef> _lights;

    /** @brief Constructs an empty bounding volume hierarchy. */
    constexpr Bvh() noexcept = default;

    /**
     * @brief Constructs a bounding volume hierarchy.
     *
     * @param[in] nodes      The nodes of the bounding volume hierarchy.
     * @param[in] primitives The primitives referenced by the bounding volume
     *                       hierarchy.
     * @param[in] spheres    The spheres of the bounding volume hierarchy.
     * @param[in] lights     The emissive primitives of the bounding volume
     *                       hierarchy.
     */
    constexpr Bvh(
        std::vector<Node> nodes,
        std::vector<PrimitiveRef> primitives,
        std::vector<Sphere> spheres,
        std::vector<PrimitiveRef> lights
    ) noexcept
        : _nodes(std::move(nodes)),
          _primitives(std::move(primitives)),
          _spheres(std::move(spheres)),
          _lights(std::move(lights)) { }

    /**
     * @brief Returns the bin index for a coordinate.
     *
     * @param[in] c      The coordinate.
     * @param[in] origin The origin on the axis.
     * @param[in] scale  The scale factor on the axis.
     * @return The bin index for the coordinate.
     *
     * @warning The behavior is undefined if `c` is less than `origin`, or if
     * `scale` is less than or equal to zero.
     */
    static constexpr isize bin_index(f32 c, f32 origin, f32 scale) noexcept {
        assert(c >= origin);
        assert(scale > 0.0F);
        return std::min(static_cast<isize>((c - origin) * scale), BINS - 1);
    }

    /**
     * @brief Tries to find the best split for the specified primitives.
     *
     * @param[in] items          The primitives to split.
     * @param[in] bounds         The bounding box enclosing the primitives.
     * @param[in] centroidBounds The bounding box enclosing the centroids of the
     *                           primitives.
     * @return The best split for the specified primitives, or `std::nullopt` if
     * no split is found.
     */
    static constexpr std::optional<Split> find_split(
        std::span<const Item> items,
        const Bounds& bounds,
        const Bounds& centroidBounds
    ) noexcept {
        std::optional<Split> split;
        f32 area = bounds.area();
        f32 invArea = (area > 0.0F) ? 1.0F / area : 0.0F;
        Vec3 extent = centroidBounds.extent();
        for (isize axis = 0; axis < 3; axis++) {
            if (extent[axis] <= 0.0F) {
                continue;
            }
            f32 origin = centroidBounds.min[axis];
            f32 scale = static_cast<f32>(BINS) / extent[axis];
            std::array<Bin, BINS> bins;
            for (const Item& item : items) {
                Bin& bin = bins[bin_index(item.centroid[axis], origin, scale)];
                bin.bounds = bin.bounds.merge_with(item.bounds);
                bin.count++;
            }
            std::array<f32, BINS - 1> leftArea;
            std::array<isize, BINS - 1> leftCount;
            Bounds accBounds = Bounds::empty();
            isize accCount = 0;
            for (isize i = 0; i < BINS - 1; i++) {
                accBounds = accBounds.merge_with(bins[i].bounds);
                accCount += bins[i].count;
                leftArea[i] = (accCount > 0) ? accBounds.area() : 0.0F;
                leftCount[i] = accCount;
            }
            accBounds = Bounds::empty();
            accCount = 0;
            for (isize i = BINS - 1; i >= 1; i--) {
                accBounds = accBounds.merge_with(bins[i].bounds);
                accCount += bins[i].count;
                if ((accCount == 0) || (leftCount[i - 1] == 0)) {
                    continue;
                }
                f32 cost = TRAVERSAL_COST
                    + INTERSECT_COST * invArea
                        * (leftArea[i - 1] * static_cast<f32>(leftCount[i - 1])
                           + accBounds.area() * static_cast<f32>(accCount));
                if (!split || (cost < split->cost)) {
                    split = {
                        .axis = axis,
                        .origin = origin,
                        .scale = scale,
                        .bin = i,
                        .cost = cost
                    };
                }
            }
        }
        return split;
    }

    /**
     * @brief Builds a bounding volume hierarchy.
     *
     * @param[in, out] nodes The nodes of the bounding volume hierarchy.
     * @param[in, out] items The primitives enclosed inside the current node.
     * @param[in]      first The index of the first primitive.
     */
    static constexpr void build(
        std::vector<Node>& nodes,
        std::span<Item> items,
        isize first
    ) {
        Bounds bounds = Bounds::empty();
        Bounds centroidBounds = Bounds::empty();
        for (const Item& item : items) {
            bounds = bounds.merge_with(item.bounds);
            centroidBounds = centroidBounds.merge_with(
                Bounds::from_point(item.centroid)
            );
        }
        std::optional<Split> split = find_split(items, bounds, centroidBounds);
        isize count = std::ssize(items);
        f32 leafCost = static_cast<f32>(count) * INTERSECT_COST;
        if (!split || ((count <= MAX_LEAF_SIZE) && (leafCost <= split->cost))) {
            nodes.emplace_back(bounds, first, count);
            return;
        }
        auto middle = std::ranges::partition(
            items,
            [&](const Item& item) {
                const auto& [axis, origin, scale, bin, _] = *split;
                return bin_index(item.centroid[axis], origin, scale) < bin;
            }
        );
        isize index = std::ssize(nodes);
        nodes.emplace_back(bounds, -1, 0);
        isize leftCount = middle.begin() - items.begin();
        build(nodes, items.subspan(0, leftCount), first);
        nodes[index].rightOrFirst = std::ssize(nodes);
        build(nodes, items.subspan(leftCount), first + leftCount);
    }

public:

    /**
     * @brief Constructs a bounding volume hierarchy for a scene.
     *
     * @param[in] scene The scene.
     * @return A bounding volume hierarchy for the scene.
     */
    static constexpr Bvh from_scene(const Scene& scene) {
        std::vector<PrimitiveRef> primitives;
        std::vector<Bounds> bounds;
        for (
            const auto& [index, sphere] : std::views::enumerate(scene.spheres)
        ) {
            primitives.emplace_back(PrimitiveKind::SPHERE, index);
            bounds.emplace_back(make_bounds(sphere));
        }
        if (primitives.empty()) {
            return Bvh();
        }
        std::vector<Node> nodes;
        std::vector<Item> items;
        for (
            const auto& [p, b]
                : std::views::zip(primitives, bounds) | std::views::as_const
        ) {
            items.emplace_back(p, b, b.centroid());
        }
        build(nodes, items, 0);
        primitives.clear();
        std::vector<Sphere> spheres;
        std::vector<PrimitiveRef> lights;
        for (const Item& item : items) {
            switch (item.primitive.kind) {
                case PrimitiveKind::SPHERE: {
                    const Sphere& sphere = scene.spheres[item.primitive.index];
                    PrimitiveRef primitive = {
                        .kind = PrimitiveKind::SPHERE,
                        .index = std::ssize(spheres)
                    };
                    primitives.push_back(primitive);
                    spheres.push_back(sphere);
                    if (scene.materials[sphere.materialIndex].is_emissive()) {
                        lights.push_back(primitive);
                    }
                    break;
                }
                default:
                    std::unreachable();
            }
        }
        return Bvh(
            std::move(nodes),
            std::move(primitives),
            std::move(spheres),
            std::move(lights)
        );
    }

    /**
     * @brief Returns the emissive primitives of this bounding volume hierarchy.
     *
     * @return The emissive primitives of this bounding volume hierarchy.
     */
    constexpr std::span<const PrimitiveRef> lights() const noexcept {
        return _lights;
    }

    /**
     * @brief Samples a direction from a point towards a primitive.
     *
     * @param[in] primitive The primitive.
     * @param[in] point     The point.
     * @param[in] u1        A uniform random number in `[0.0F, 1.0F)`.
     * @param[in] u2        A uniform random number in `[0.0F, 1.0F)`.
     * @return The sampled direction, or `std::nullopt` if the primitive cannot
     * be sampled from the point.
     */
    constexpr std::optional<DirectionSample> sample_direction(
        const PrimitiveRef& primitive,
        const Vec3& point,
        f32 u1,
        f32 u2
    ) const noexcept {
        switch (primitive.kind) {
            case PrimitiveKind::SPHERE:
                return cgx::sample_direction(
                    _spheres[primitive.index],
                    point,
                    u1,
                    u2
                );
            default:
                std::unreachable();
        }
    }

    /**
     * @brief Returns the probability density with which `sample_direction()`
     * would have sampled the direction of a ray that hit a primitive.
     *
     * @param[in] ray The ray.
     * @param[in] hit The intersection between the ray and the primitive.
     * @return The probability density (per solid angle).
     */
    constexpr f32 direction_pdf(const Ray& ray, const Hit& hit) const noexcept {
        switch (hit.primitive.kind) {
            case PrimitiveKind::SPHERE:
                return cgx::direction_pdf(
                    _spheres[hit.primitive.index],
                    ray,
                    hit
                );
            default:
                std::unreachable();
        }
    }

    /**
     * @brief Intersects a ray with this bounding volume hierarchy.
     *
     * @param[in] ray  The ray to test for intersection.
     * @param[in] tMin The minimum distance along the ray's direction.
     * @param[in] tMax The maximum distance along the ray's direction.
     * @return An intersection with the closest primitive, or `std::nullopt` if
     * no intersection is found.
     */
    std::optional<Hit> intersect(const Ray& ray, f32 tMin, f32 tMax) const {
        if (_nodes.empty()) {
            return std::nullopt;
        }
        Vec3 invDirection = ray.direction.reciprocal();
        auto slab = [&](const Bounds& bounds) {
            Vec3 t0 = (bounds.min - ray.origin) * invDirection;
            Vec3 t1 = (bounds.max - ray.origin) * invDirection;
            f32 tNear = std::max(tMin, t0.min(t1).max());
            f32 tFar = std::min(tMax, t0.max(t1).min());
            return (tNear <= tFar) ? tNear : MISS;
        };
        f32 tNearRoot = slab(_nodes[0].bounds);
        if (tNearRoot == MISS) {
            return std::nullopt;
        }
        std::array<Entry, MAX_STACK_SIZE> stack;
        isize size = 0;
        auto push = [&](isize index, f32 tNear) {
            assert(size < MAX_STACK_SIZE);
            stack[size++] = { .index = index, .tNear = tNear };
        };
        auto pop = [&]() {
            assert(size > 0);
            return stack[--size];
        };
        push(0, tNearRoot);
        std::optional<std::pair<PrimitiveRef, f32>> closest;
        while (size > 0) {
            auto [index, tNear] = pop();
            if (tNear > tMax) {
                continue;
            }
            const Node& node = _nodes[index];
            if (node.count == 0) {
                isize nearIndex = index + 1;
                isize farIndex = node.rightOrFirst;
                f32 tNearChild = slab(_nodes[nearIndex].bounds);
                f32 tFarChild = slab(_nodes[farIndex].bounds);
                if (tNearChild > tFarChild) {
                    std::swap(nearIndex, farIndex);
                    std::swap(tNearChild, tFarChild);
                }
                if (tFarChild != MISS) {
                    push(farIndex, tFarChild);
                }
                if (tNearChild != MISS) {
                    push(nearIndex, tNearChild);
                }
            } else {
                auto children = std::span(
                    _primitives.begin() + node.rightOrFirst,
                    node.count
                );
                for (const PrimitiveRef& child : children) {
                    std::optional<f32> t;
                    switch (child.kind) {
                        case PrimitiveKind::SPHERE:
                            t = cgx::intersect(
                                _spheres[child.index],
                                ray,
                                tMin,
                                tMax
                            );
                            break;
                        default:
                            std::unreachable();
                    }
                    if (t) {
                        tMax = *t;
                        closest = { child, *t };
                    }
                }
            }
        }
        if (!closest) {
            return std::nullopt;
        }
        const auto& [primitive, t] = *closest;
        switch (primitive.kind) {
            case PrimitiveKind::SPHERE:
                return make_hit(_spheres[primitive.index], primitive, ray, t);
            default:
                std::unreachable();
        }
    }

};

}

#endif
