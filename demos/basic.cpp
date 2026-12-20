#include <cstdlib>
#include <format>
#include "cgx/cgx.hpp"
#include "delta-timer.hpp"
#include "fps-counter.hpp"
#include "sdl.hpp"
#include "window.hpp"

using namespace cgx;
using namespace cgx::demos;

/** @brief The number of pixels in each row. */
static constexpr isize WIDTH = 1280;

/** @brief The number of pixels in each column. */
static constexpr isize HEIGHT = 720;

/** @brief The sensitivity for rotating the camera. */
static constexpr f32 ROTATION_SENSIVITY = 0.002F;

/** @brief The sensitivity for zooming the camera. */
static constexpr f32 ZOOM_SENSIVITY = cgx::radians(2.0F);

/** @brief The movement speed of the camera. */
static constexpr f32 SPEED = 5.0F;

/** @brief The movement speed of the camera while sprinting. */
static constexpr f32 SPRINT_SPEED = 15.0F;

/**
 * @brief Handles pending events and inputs.
 *
 * @param[in, out] deltaTimer  A helper for measuring the delta time.
 * @param[in, out] camera      The camera looking at the scene.
 * @param[in, out] accumulator The accumulator to render the scene to.
 * @return `true` if the application should continue, `false` otherwise.
 */
static bool handle_events_and_inputs(
    DeltaTimer& deltaTimer,
    Camera& camera,
    Accumulator& accumulator
) noexcept {
    bool moved = false;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_EVENT_QUIT:
                return false;
            case SDL_EVENT_KEY_DOWN:
                if (event.key.scancode == SDL_SCANCODE_ESCAPE) {
                    return false;
                }
                break;
            case SDL_EVENT_MOUSE_MOTION:
                camera.adjust_pitch(-event.motion.yrel * ROTATION_SENSIVITY);
                camera.adjust_yaw(-event.motion.xrel * ROTATION_SENSIVITY);
                moved = true;
                break;
            case SDL_EVENT_MOUSE_WHEEL:
                camera.adjust_fov(-event.wheel.y * ZOOM_SENSIVITY);
                moved = true;
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (event.button.button == SDL_BUTTON_MIDDLE) {
                    camera.set_fov(Camera::DEFAULT_FOV);
                    moved = true;
                }
                break;
            default:
                break;
        }
    }
    const bool* keys = SDL_GetKeyboardState(nullptr);
    f32 speed = keys[SDL_SCANCODE_LSHIFT] ? SPRINT_SPEED : SPEED;
    f32 deltaTime = deltaTimer.tick();
    auto axis = [&](SDL_Scancode pos, SDL_Scancode neg) {
        return (keys[pos] ? 1.0F : 0.0F) - (keys[neg] ? 1.0F : 0.0F);
    };
    Vec3 horizontal = {
        .x = axis(SDL_SCANCODE_D, SDL_SCANCODE_A),
        .y = 0.0F,
        .z = axis(SDL_SCANCODE_S, SDL_SCANCODE_W)
    };
    if ((horizontal.x != 0.0F) || (horizontal.z != 0.0F)) {
        Vec3 delta = horizontal.normalize() * speed * deltaTime;
        camera.adjust_position(delta, Space::VIEW);
        moved = true;
    }
    Vec3 vertical = {
        .x = 0.0F,
        .y = axis(SDL_SCANCODE_Q, SDL_SCANCODE_E),
        .z = 0.0F
    };
    if (vertical.y != 0.0F) {
        Vec3 delta = vertical.normalize() * speed * deltaTime;
        camera.adjust_position(delta, Space::WORLD);
        moved = true;
    }
    if (moved) {
        accumulator.reset();
    }
    return true;
}

int main() {
    Scene scene = {
        .materials = {
            {
                .base = Color::splat(1.0F),
                .metallic = 0.0F,
                .roughness = 1.0F,
                .transmission = 0.0F,
                .ior = 1.5,
                .absorption = Color::splat(0.0F),
                .emission = Color::splat(0.0F)
            },
            {
                .base = { 1.0F, 0.0F, 0.0F },
                .metallic = 0.0F,
                .roughness = 0.0F,
                .transmission = 0.0F,
                .ior = 1.5,
                .absorption = Color::splat(0.0F),
                .emission = Color::splat(0.0F)
            },
            {
                .base = Color::splat(1.0F),
                .metallic = 0.0F,
                .roughness = 1.0F,
                .transmission = 0.0F,
                .ior = 1.5,
                .absorption = Color::splat(0.0F),
                .emission = Color::splat(1.0F)
            },
            {
                .base = Color::splat(1.0F),
                .metallic = 0.0F,
                .roughness = 0.0F,
                .transmission = 1.0F,
                .ior = 1.5F,
                .absorption = { 1.0F, 1.0F, 0.0F },
                .emission = Color::splat(0.0F)
            },
        },
        .spheres = {
            {
                .center = { .x = 0.0F, .y = -501.0F, .z = 0.0F },
                .radius = 500.0F,
                .materialIndex = 0
            },
            {
                .center = { .x = -2.0F, .y = 0.0F, .z = 4.0F },
                .radius = 1.0F,
                .materialIndex = 1
            },
            {
                .center = { .x = 0.0F, .y = -1.0F, .z = 3.0F },
                .radius = 1.0F,
                .materialIndex = 2
            },
            {
                .center = { .x = 2.0F, .y = 0.0F, .z = 4.0F },
                .radius = 1.0F,
                .materialIndex = 3
            }
        },
        .camera = Camera::builder().build()
    };
    ThreadPool threadPool;
    Framebuffer framebuffer(WIDTH, HEIGHT);
    Accumulator accumulator(WIDTH, HEIGHT);
    SdlContext context;
    Window window("Basic", WIDTH, HEIGHT);
    DeltaTimer deltaTimer;
    FpsCounter fpsCounter;
    while (handle_events_and_inputs(deltaTimer, scene.camera, accumulator)) {
        cgx::pathtrace(scene, threadPool, accumulator);
        accumulator.resolve(threadPool, framebuffer);
        window.draw(framebuffer);
        if (std::optional<f64> fps = fpsCounter.tick()) {
            window.set_title(
                std::format(
                    "Basic | {} Frames | {:.1F} FPS",
                    accumulator.passes(),
                    *fps
                )
            );
        }
    }
    return EXIT_SUCCESS;
}
