#include <cmath>
#include "cgx/color.hpp"
#include "cgx/mat3.hpp"
#include "cgx/pathtracer.hpp"
#include "cgx/pixel.hpp"
#include "cgx/types.hpp"
#include "cgx/vec3.hpp"
#include "ray.hpp"

namespace cgx {

static constexpr Color trace_ray(const Ray& ray) noexcept {
    return Color::splat(0.0F);
}

CGX_API void pathtrace(const Scene& scene, Framebuffer& framebuffer) {
    f32 width = static_cast<f32>(framebuffer.width());
    f32 height = static_cast<f32>(framebuffer.height());
    f32 pixelSize = 2.0F * std::tan(scene.camera.fov() * 0.5F) / height;
    Vec3 position = scene.camera.position();
    Mat3 viewToWorld = scene.camera.orientation().to_mat3();
    for (isize y = 0; y < framebuffer.height(); y++) {
        for (isize x = 0; x < framebuffer.width(); x++) {
            Vec3 direction = {
                .x = (-0.5F * width + 0.5F + static_cast<f32>(x)) * pixelSize,
                .y = (0.5F * height - 0.5F - static_cast<f32>(y)) * pixelSize,
                .z = -1.0F
            };
            Ray ray = {
                .origin = position,
                .direction = (viewToWorld * direction).normalize()
            };
            Color color = trace_ray(ray).clamp(0.0F, 1.0F).to_srgb();
            framebuffer[y][x] = Pixel::from_color(color);
        }
    }
}

}
