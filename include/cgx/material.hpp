#ifndef CGX_MATERIAL_HPP
#define CGX_MATERIAL_HPP

#include "cgx/color.hpp"

namespace cgx {

/** @brief A material of a surface. */
struct Material {

    /**
     * @brief The base color of this material.
     *
     * @note This property corresponds to the albedo for dielectrics, and to the
     * reflectance at normal incidence (`F0`) for metals.
     */
    Color base;

    /**
     * @brief The metalness of this material.
     *
     * @note This property must be between `0.0F` and `1.0F` (inclusive). A
     * value of `0.0F` describes a pure dielectric, a value of `1.0F` a pure
     * metal.
     */
    f32 metallic;

    /**
     * @brief The roughness of this material.
     *
     * @note This property must be between `0.0F` and `1.0F` (inclusive). A
     * value of `0.0F` describes a perfectly smooth, mirror-like surface, a
     * value of `1.0F` a very rough one.
     */
    f32 roughness;

    /**
     * @brief The transmission of this material.
     *
     * @note This property must be between `0.0F` and `1.0F` (inclusive). A
     * value of `0.0F` describes a fully opaque surface, values higher than that
     * correspond to the fraction of light that is transmitted through the
     * surface (refracted) instead of being scattered diffusely.
     */
    f32 transmission;

    /**
     * @brief The index of refraction of this material.
     *
     * @note This property must be greater than or equal to `1.0F`.
     */
    f32 ior;

    /**
     * @brief The absorption of light inside this material.
     *
     * @note This property is only relevant for transmissive surfaces. A value
     * of `0.0F` for each channel indicates no absorption, values higher than
     * that correspond to the attenuation of light per world unit while
     * traveling through the volume of the material.
     */
    Color absorption;

    /**
     * @brief The radiance emitted by this material.
     *
     * @note A value of `0.0F` for each channel indicates a non-emissive
     * surface.
     */
    Color emission;

    /**
     * @brief Determines whether this material emits light.
     *
     * @return `true` if this material emits light, `false` otherwise.
     */
    constexpr bool is_emissive() const noexcept {
        return emission.max() > 0.0F;
    }

};

}

#endif
