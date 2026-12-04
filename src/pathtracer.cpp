#include <algorithm>
#include <cmath>
#include <future>
#include <vector>
#include "bvh.hpp"
#include "cgx/color.hpp"
#include "cgx/mat3.hpp"
#include "cgx/pathtracer.hpp"
#include "cgx/pixel.hpp"
#include "cgx/types.hpp"
#include "cgx/util.hpp"
#include "cgx/vec3.hpp"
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
    Framebuffer& framebuffer
) {
    Bvh bvh = Bvh::from_scene(scene);
    isize width = framebuffer.width();
    isize height = framebuffer.height();
    f32 pixelSize = 2.0F * std::tan(scene.camera.fov() * 0.5F)
        / static_cast<f32>(height);
    Vec3 position = scene.camera.position();
    Mat3 viewToWorld = scene.camera.orientation();
    std::vector<std::future<void>> tasks;
    for (isize tileY = 0; tileY < height; tileY += Tile::SIZE) {
        for (isize tileX = 0; tileX < width; tileX += Tile::SIZE) {
            Tile tile = { .x = tileX, .y = tileY };
            auto render_tile = [&, tile]() {
                isize endX = std::min(tile.x + Tile::SIZE, width);
                isize endY = std::min(tile.y + Tile::SIZE, height);
                for (isize y = tile.y; y < endY; y++) {
                    for (isize x = tile.x; x < endX; x++) {
                        Vec3 direction = {
                            .x = (-0.5F * static_cast<f32>(width) + 0.5F
                                + static_cast<f32>(x)) * pixelSize,
                            .y = (0.5F * static_cast<f32>(height) - 0.5F
                                - static_cast<f32>(y)) * pixelSize,
                            .z = -1.0F
                        };
                        Ray ray = {
                            .origin = position,
                            .direction = (viewToWorld * direction).normalize()
                        };
                        Color color = trace_ray(bvh, ray)
                            .clamp(0.0F, 1.0F)
                            .to_srgb();
                        framebuffer[y][x] = Pixel::from_color(color);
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
}

}
