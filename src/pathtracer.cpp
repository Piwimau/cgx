#include <algorithm>
#include <bit>
#include <cmath>
#include <functional>
#include <optional>
#include <span>
#include <utility>
#include <vector>
#include "bsdf.hpp"
#include "bvh.hpp"
#include "cgx/color.hpp"
#include "cgx/mat3.hpp"
#include "cgx/pathtracer.hpp"
#include "cgx/types.hpp"
#include "cgx/util.hpp"
#include "cgx/vec3.hpp"
#include "medium-stack.hpp"
#include "primitive.hpp"
#include "prng.hpp"
#include "ray.hpp"

namespace cgx {

/** @brief A tile to be rendered. */
struct Tile {

    /** @brief The size of a tile. */
    static constexpr isize SIZE = 32;

    /** @brief The first column of the tile. */
    isize x;

    /** @brief The first row of the tile. */
    isize y;

};

/** @brief The maximum number of recursive bounces. */
static constexpr isize MAX_BOUNCES = 32;

/** @brief The number of bounces after which Russian roulette starts. */
static constexpr isize ROULETTE_START = 4;

/**
 * @brief Constructs a stack of nested media enclosing a point.
 *
 * @param[in] scene The scene.
 * @param[in] point The point (e.g., the camera position).
 * @return A stack of nested media enclosing the point.
 */
static constexpr MediumStack make_media(const Scene& scene, const Vec3& point) {
    std::vector<std::pair<f32, isize>> enclosing;
    for (const Sphere& sphere : scene.spheres) {
        bool transmissive = scene.materials[sphere.materialIndex].transmission
            > 0.0F;
        f32 distanceSquared = (point - sphere.center).norm_squared();
        if (transmissive && (distanceSquared < sphere.radius * sphere.radius)) {
            enclosing.emplace_back(sphere.radius, sphere.materialIndex);
        }
    }
    std::ranges::sort(enclosing, std::greater<std::pair<f32, isize>>());
    MediumStack media;
    for (const auto& [_, materialIndex] : enclosing) {
        media.push(materialIndex);
    }
    return media;
}

/**
 * @brief Returns the power heuristic weight of a sampling strategy.
 *
 * @param[in] pdf      The density of the strategy that produced the sample.
 * @param[in] otherPdf The density of the other strategy for the same sample.
 * @return The weight of the sample.
 */
static constexpr f32 power_heuristic(f32 pdf, f32 otherPdf) noexcept {
    f32 squared = pdf * pdf;
    return squared / (squared + otherPdf * otherPdf);
}

/**
 * @brief Creates a ray leaving a surface in a specified direction.
 *
 * @param[in] hit       The point on the surface.
 * @param[in] direction The direction (normalized).
 * @return A ray with an origin offset to the side of the surface the direction
 * points to.
 */
static constexpr Ray spawn_ray(
    const Hit& hit,
    const Vec3& direction
) noexcept {
    Vec3 normal = (hit.normal.dot(direction) >= 0.0F)
        ? hit.normal
        : -hit.normal;
    constexpr f32 ORIGIN = 1.0F / 32.0F;
    constexpr f32 FLOAT_SCALE = 1.0F / 65536.0F;
    constexpr f32 INT_SCALE = 256.0F;
    auto offset = [&](f32 o, f32 n) {
        if (std::abs(o) < ORIGIN) {
            return o + FLOAT_SCALE * n;
        }
        i32 ulps = static_cast<i32>(INT_SCALE * n);
        i32 bits = std::bit_cast<i32>(o);
        return std::bit_cast<f32>(bits + ((o < 0.0F) ? -ulps : ulps));
    };
    return {
        .origin = {
            .x = offset(hit.point.x, normal.x),
            .y = offset(hit.point.y, normal.y),
            .z = offset(hit.point.z, normal.z)
        },
        .direction = direction
    };
}

/**
 * @brief Estimates the direct illumination at a point by sampling one light.
 *
 * @param[in]      scene The scene.
 * @param[in]      bvh   A bounding volume hierarchy of the scene.
 * @param[in]      bsdf  The BSDF at the point.
 * @param[in]      hit   The point.
 * @param[in, out] prng  A pseudorandom number generator.
 * @return The contribution of the sampled light, weighted for multiple
 * importance sampling.
 */
static constexpr Color sample_light(
    const Scene& scene,
    const Bvh& bvh,
    const Bsdf& bsdf,
    const Hit& hit,
    Xoshiro128StarStar& prng
) noexcept {
    std::span<const PrimitiveRef> lights = bvh.lights();
    if (lights.empty()) {
        return Color::splat(0.0F);
    }
    const PrimitiveRef& light = lights[prng.next_u32() % lights.size()];
    f32 u1 = prng.next_f32();
    f32 u2 = prng.next_f32();
    std::optional<DirectionSample> sample = bvh.sample_direction(
        light,
        hit.point,
        u1,
        u2
    );
    if (!sample) {
        return Color::splat(0.0F);
    }
    Color f = bsdf.eval(sample->direction);
    if (f.max() <= 0.0F) {
        return Color::splat(0.0F);
    }
    std::optional<Hit> blocker = bvh.intersect(
        spawn_ray(hit, sample->direction),
        0.0F,
        INF
    );
    if (!blocker || (blocker->primitive != light)) {
        return Color::splat(0.0F);
    }
    f32 lightPdf = sample->pdf / static_cast<f32>(lights.size());
    f32 cosine = std::abs(hit.normal.dot(sample->direction));
    f32 weight = power_heuristic(lightPdf, bsdf.pdf(sample->direction));
    return f * scene.materials[blocker->materialIndex].emission
        * (cosine * weight / lightPdf);
}

/**
 * @brief Traces a ray through a scene.
 *
 * @param[in]      scene The scene to trace the ray through.
 * @param[in]      bvh   A bounding volume hierarchy of the scene.
 * @param[in]      ray   The ray to trace.
 * @param[in]      media A stack of nested media.
 * @param[in, out] prng  A pseudorandom number generator.
 * @return The color of the corresponding pixel.
 */
static constexpr Color trace_ray(
    const Scene& scene,
    const Bvh& bvh,
    Ray ray,
    MediumStack media,
    Xoshiro128StarStar& prng
) noexcept {
    Color radiance = Color::splat(0.0F);
    Color throughput = Color::splat(1.0F);
    f32 etaScale = 1.0F;
    f32 bsdfPdf = 0.0F;
    for (isize bounce = 0; bounce < MAX_BOUNCES; bounce++) {
        std::optional<Hit> hit = bvh.intersect(ray, 0.0F, INF);
        if (!hit) {
            break;
        }
        std::optional<isize> current = media.top();
        if (current) {
            const Color& absorption = scene.materials[*current].absorption;
            Color transmittance = {
                .r = std::exp(-absorption.r * hit->t),
                .g = std::exp(-absorption.g * hit->t),
                .b = std::exp(-absorption.b * hit->t)
            };
            throughput *= transmittance;
        }
        const Material& material = scene.materials[hit->materialIndex];
        Color emission = material.emission;
        if ((bounce > 0) && material.is_emissive()) {
            f32 lightPdf = bvh.direction_pdf(ray, *hit)
                / static_cast<f32>(bvh.lights().size());
            emission *= power_heuristic(bsdfPdf, lightPdf);
        }
        radiance += throughput * emission;
        Vec3 wo = -ray.direction;
        bool entering = hit->normal.dot(wo) >= 0.0F;
        f32 iorNear = current ? scene.materials[*current].ior : 1.0F;
        f32 iorFar = material.ior;
        if (!entering) {
            std::optional<isize> outside = media.top_without(
                hit->materialIndex
            );
            iorFar = outside ? scene.materials[*outside].ior : 1.0F;
        }
        f32 eta = iorFar / iorNear;
        Bsdf bsdf(material, hit->normal, wo, eta);
        radiance += throughput * sample_light(scene, bvh, bsdf, *hit, prng);
        f32 u1 = prng.next_f32();
        f32 u2 = prng.next_f32();
        f32 u3 = prng.next_f32();
        std::optional<BsdfSample> sample = bsdf.sample(u1, u2, u3);
        if (!sample) {
            break;
        }
        throughput *= sample->weight;
        bsdfPdf = sample->pdf;
        if (sample->transmitted) {
            if (entering) {
                media.push(hit->materialIndex);
            } else {
                media.pop(hit->materialIndex);
            }
            etaScale *= eta * eta;
        }
        ray = spawn_ray(*hit, sample->direction);
        if (bounce >= ROULETTE_START) {
            f32 q = std::min(throughput.max() * etaScale, 0.95F);
            if (prng.next_f32() >= q) {
                break;
            }
            throughput *= 1.0F / q;
        }
    }
    return radiance;
}

CGX_API void pathtrace(
    const Scene& scene,
    ThreadPool& threadPool,
    Accumulator& accumulator
) {
    Bvh bvh = Bvh::from_scene(scene);
    isize width = accumulator.width();
    isize height = accumulator.height();
    f32 offsetX = -0.5F * static_cast<f32>(width);
    f32 offsetY = 0.5F * static_cast<f32>(height);
    f32 pixelSize = 2.0F * std::tan(scene.camera.fov() * 0.5F)
        / static_cast<f32>(height);
    Vec3 position = scene.camera.position();
    MediumStack media = make_media(scene, position);
    Mat3 viewToWorld = scene.camera.orientation();
    u64 pass = static_cast<u64>(accumulator.passes());
    for (isize tileY = 0; tileY < height; tileY += Tile::SIZE) {
        for (isize tileX = 0; tileX < width; tileX += Tile::SIZE) {
            Tile tile = { .x = tileX, .y = tileY };
            auto render_tile = [&, tile]() {
                isize endX = std::min(tile.x + Tile::SIZE, width);
                isize endY = std::min(tile.y + Tile::SIZE, height);
                for (isize y = tile.y; y < endY; y++) {
                    for (isize x = tile.x; x < endX; x++) {
                        u64 index = static_cast<u64>(y * width + x);
                        Xoshiro128StarStar prng((index << 32) | pass);
                        f32 jitterX = prng.next_f32();
                        f32 jitterY = prng.next_f32();
                        Vec3 direction = {
                            .x = (offsetX + jitterX + static_cast<f32>(x))
                                * pixelSize,
                            .y = (offsetY - jitterY - static_cast<f32>(y))
                                * pixelSize,
                            .z = -1.0F
                        };
                        Ray ray = {
                            .origin = position,
                            .direction = (viewToWorld * direction).normalize()
                        };
                        accumulator[y][x] += trace_ray(
                            scene,
                            bvh,
                            ray,
                            media,
                            prng
                        );
                    }
                }
            };
            threadPool.post(std::move(render_tile));
        }
    }
    threadPool.wait_idle();
    accumulator.finish_pass();
}

}
