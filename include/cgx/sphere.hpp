#ifndef CGX_SPHERE_HPP
#define CGX_SPHERE_HPP

#include "cgx/types.hpp"
#include "cgx/vec3.hpp"

namespace cgx {

/** @brief A sphere. */
struct Sphere {

    /** @brief The center of this sphere. */
    Vec3 center;

    /** @brief The radius of this sphere. */
    f32 radius;

    /** @brief The index of the material of this sphere. */
    isize materialIndex;

};

}

#endif
