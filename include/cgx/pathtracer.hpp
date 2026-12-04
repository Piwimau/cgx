#ifndef CGX_PATHTRACER_HPP
#define CGX_PATHTRACER_HPP

#include "cgx/api.hpp"
#include "cgx/framebuffer.hpp"
#include "cgx/scene.hpp"
#include "cgx/thread-pool.hpp"

namespace cgx {

/**
 * @brief Renders a scene using pathtracing.
 *
 * @param[in]      scene       The scene to render.
 * @param[in, out] threadPool  A thread pool for accelerating the computation.
 * @param[out]     framebuffer The framebuffer to render the scene to.
 */
CGX_API void pathtrace(
    const Scene& scene,
    ThreadPool& threadPool,
    Framebuffer& framebuffer
);

}

#endif
