#ifndef CGX_RAY_HPP
#define CGX_RAY_HPP

#include "cgx/vec3.hpp"

namespace cgx {

/** @brief A ray. */
struct Ray {

    /** @brief The point at which this ray originates. */
    Vec3 origin;

    /** @brief The direction in which this ray travels. */
    Vec3 direction;

};

}

#endif
