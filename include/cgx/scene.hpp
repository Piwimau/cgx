#ifndef CGX_SCENE_HPP
#define CGX_SCENE_HPP

#include <vector>
#include "cgx/camera.hpp"
#include "cgx/material.hpp"
#include "cgx/sphere.hpp"

namespace cgx {

/** @brief A scene. */
struct Scene {

    /** @brief The materials used in this scene. */
    std::vector<Material> materials;

    /** @brief The spheres placed in this scene. */
    std::vector<Sphere> spheres;

    /** @brief The camera placed in this scene. */
    Camera camera;

};

}

#endif
