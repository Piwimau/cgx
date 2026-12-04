#ifndef CGX_PATHTRACER_HPP
#define CGX_PATHTRACER_HPP

#include "cgx/accumulator.hpp"
#include "cgx/api.hpp"
#include "cgx/scene.hpp"
#include "cgx/thread-pool.hpp"

namespace cgx {

/**
 * @brief Renders a scene using pathtracing.
 *
 * @param[in]      scene       The scene to render.
 * @param[in, out] threadPool  A thread pool for accelerating the computation.
 * @param[out]     accumulator The accumulator to render the scene to.
 */
CGX_API void pathtrace(
    const Scene& scene,
    ThreadPool& threadPool,
    Accumulator& accumulator
);

}

#endif
