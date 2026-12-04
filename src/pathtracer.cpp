#include <algorithm>
#include <cmath>
#include <future>
#include <vector>
#include "bvh.hpp"
#include "cgx/color.hpp"
#include "cgx/mat3.hpp"
#include "cgx/pathtracer.hpp"
#include "cgx/types.hpp"
#include "cgx/util.hpp"
#include "cgx/vec3.hpp"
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

/**
 * @brief Traces a ray through a scene.
 *
 * @param[in] bvh A bounding volume hierarchy of the scene.
 * @param[in] ray The ray to trace.
 * @return The color of the corresponding pixel.
 */
static constexpr Color trace_ray(const Bvh& bvh, const Ray& ray) noexcept {
    std::optional<PrimitiveHit> hit = bvh.intersect(ray, 0.0F, INF);
    if (!hit) {
        return Color::splat(0.0F);
    }
    return { .r = hit->normal.x, .g = hit->normal.y, .b = hit->normal.z };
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
    Mat3 viewToWorld = scene.camera.orientation();
    u64 pass = static_cast<u64>(accumulator.passes());
    std::vector<std::future<void>> tasks;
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
                        accumulator[y][x] += trace_ray(bvh, ray);
                    }
                }
            };
            tasks.emplace_back(threadPool.submit(std::move(render_tile)));
        }
    }
    for (const std::future<void>& task : tasks) {
        task.wait();
    }
    for (std::future<void>& task : tasks) {
        task.get();
    }
    accumulator.finish_pass();
}

}
