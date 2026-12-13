#ifndef CGX_BSDF_HPP
#define CGX_BSDF_HPP

#include <algorithm>
#include <cassert>
#include <cmath>
#include <optional>
#include "cgx/color.hpp"
#include "cgx/material.hpp"
#include "cgx/types.hpp"
#include "cgx/util.hpp"
#include "cgx/vec3.hpp"
#include "frame.hpp"

namespace cgx {

/** @brief A sample from a BSDF. */
struct BsdfSample {

    /** @brief The sampled direction (in world space, normalized). */
    Vec3 direction;

    /** @brief The weight of this sample. */
    Color weight;

    /** @brief The probability density of this sample (per solid angle). */
    f32 pdf;

    /**
     * @brief Whether the direction points to the opposite side of the surface
     * (as seen from the outgoing direction).
     */
    bool transmitted;

};

/**
 * @brief A microfacet BSDF of a material.
 *
 * @note The BSDF combines a Lambertian diffuse lobe, a specular reflection lobe
 * and a specular transmission lobe. The specular lobes use a Trowbridge-Reitz
 * (GGX) normal distribution, a Schlick-GGX geometry term and the Schlick
 * approximation of the Fresnel equations.
 */
class Bsdf final {
private:

    /** @brief The smallest supported microfacet roughness. */
    static constexpr f32 MIN_ALPHA = 0.001F;

    /**
     * @brief The smallest supported distance of the relative index of
     * refraction to `1.0F`.
     *
     * @note The transmission lobe is degenerate (i.e., a delta distribution)
     * for `eta == 1.0F`, because the refracted direction no longer depends on
     * the microfacet normal.
     */
    static constexpr f32 MIN_ETA_DELTA = 0.001F;

    /**
     * @brief The smallest selection weight of a lobe that exists.
     *
     * @note This guarantees that every lobe with a non-zero contribution can
     * actually be sampled, which keeps the estimator unbiased.
     */
    static constexpr f32 MIN_LOBE_WEIGHT = 0.01F;

    /** @brief The shading frame. */
    Frame _frame;

    /** @brief The outgoing direction (in local space). */
    Vec3 _wo;

    /** @brief The base color. */
    Color _base;

    /** @brief The metalness. */
    f32 _metallic;

    /** @brief The microfacet roughness. */
    f32 _alpha;

    /** @brief The relative index of refraction (transmitted over incident). */
    f32 _eta;

    /** @brief The weight of the diffuse lobe. */
    f32 _diffuseWeight = 0.0F;

    /** @brief The weight of the transmission lobe. */
    f32 _transmissionWeight = 0.0F;

    /** @brief The probability of sampling the diffuse lobe. */
    f32 _diffuseProbability = 0.0F;

    /** @brief The probability of sampling the reflection lobe. */
    f32 _specularProbability = 0.0F;

    /** @brief The probability of sampling the transmission lobe. */
    f32 _transmissionProbability = 0.0F;

    /**
     * @brief Moves a relative index of refraction away from `1.0F` (if
     * necessary).
     *
     * @param[in] eta The relative index of refraction.
     * @return The (possibly adjusted) relative index of refraction.
     */
    static constexpr f32 nudge_eta(f32 eta) noexcept {
        return (std::abs(eta - 1.0F) < MIN_ETA_DELTA)
            ? 1.0F + MIN_ETA_DELTA
            : eta;
    }

    /**
     * @brief Returns the Schlick approximation of the Fresnel equation.
     *
     * @param[in] f0       The reflectance at normal incidence.
     * @param[in] cosTheta The cosine of the angle of incidence.
     * @return The Schlick approximation of the Fresnel equation.
     */
    static constexpr f32 fresnel_schlick(f32 f0, f32 cosTheta) noexcept {
        f32 m = 1.0F - std::clamp(cosTheta, 0.0F, 1.0F);
        f32 m2 = m * m;
        return f0 + (1.0F - f0) * (m2 * m2 * m);
    }

    /**
     * @brief Returns the Schlick approximation of the Fresnel equation.
     *
     * @param[in] f0       The reflectance at normal incidence.
     * @param[in] cosTheta The cosine of the angle of incidence.
     * @return The Schlick approximation of the Fresnel equation.
     */
    static constexpr Color fresnel_schlick(
        const Color& f0,
        f32 cosTheta
    ) noexcept {
        return {
            .r = fresnel_schlick(f0.r, cosTheta),
            .g = fresnel_schlick(f0.g, cosTheta),
            .b = fresnel_schlick(f0.b, cosTheta)
        };
    }

    /**
     * @brief Returns the Fresnel reflectance of a dielectric material.
     *
     * @param[in] cosTheta The cosine of the angle to the microfacet normal.
     * @return The Fresnel reflectance, or `1.0F` for total internal reflection.
     */
    constexpr f32 fresnel_dielectric(f32 cosTheta) const noexcept {
        f32 tmp = (_eta - 1.0F) / (_eta + 1.0F);
        f32 f0 = tmp * tmp;
        if (_eta < 1.0F) {
            f32 sin2ThetaT = (1.0F - cosTheta * cosTheta) / (_eta * _eta);
            if (sin2ThetaT >= 1.0F) {
                return 1.0F;
            }
            cosTheta = std::sqrt(1.0F - sin2ThetaT);
        }
        return fresnel_schlick(f0, cosTheta);
    }

    /**
     * @brief Returns the microfacet normal that connects the outgoing direction
     * with an incident direction.
     *
     * @param[in] wi The incident direction in local space.
     * @return The microfacet normal, or `std::nullopt` if no microfacet
     * connects the directions.
     */
    constexpr std::optional<Vec3> half_vector(const Vec3& wi) const noexcept {
        Vec3 h = ((wi.z > 0.0F) ? _wo + wi : _wo + _eta * wi).normalize();
        if (h.z < 0.0F) {
            h = -h;
        }
        if ((_wo.dot(h) <= 0.0F) || (wi.dot(h) * wi.z <= 0.0F)) {
            return std::nullopt;
        }
        return h;
    }

    /**
     * @brief Evaluates the Trowbridge-Reitz (GGX) normal distribution.
     *
     * @param[in] alpha     The microfacet roughness.
     * @param[in] cosThetaH The cosine of the angle between the microfacet
     *                      normal and the surface normal.
     * @return The density of microfacet normals per solid angle.
     */
    static constexpr f32 ggx_distribution(f32 alpha, f32 cosThetaH) noexcept {
        f32 alpha2 = alpha * alpha;
        f32 d = cosThetaH * cosThetaH * (alpha2 - 1.0F) + 1.0F;
        return alpha2 / (PI * d * d);
    }

    /**
     * @brief Evaluates the Schlick-GGX geometry term for a single direction.
     *
     * @param[in] alpha    The microfacet roughness.
     * @param[in] cosTheta The cosine of the angle to the surface normal.
     * @return The fraction of unshadowed microfacets.
     */
    static constexpr f32 schlick_ggx_geometry(
        f32 alpha,
        f32 cosTheta
    ) noexcept {
        f32 k = 0.5F * alpha;
        return cosTheta / (cosTheta * (1.0F - k) + k);
    }

    /**
     * @brief Evaluates this BSDF for a direction in local space.
     *
     * @param[in] wi The incident direction in local space.
     * @return The value of this BSDF.
     */
    constexpr Color eval_local(const Vec3& wi) const noexcept {
        if ((_wo.z <= 0.0F) || (wi.z == 0.0F)) {
            return Color::splat(0.0F);
        }
        std::optional<Vec3> h = half_vector(wi);
        if (!h) {
            return Color::splat(0.0F);
        }
        f32 cosOH = _wo.dot(*h);
        f32 cosI = std::abs(wi.z);
        f32 fresnel = fresnel_dielectric(cosOH);
        f32 d = ggx_distribution(_alpha, h->z);
        f32 g = schlick_ggx_geometry(_alpha, _wo.z)
            * schlick_ggx_geometry(_alpha, cosI);
        if (wi.z > 0.0F) {
            Color reflectance = Color::lerp(
                Color::splat(fresnel),
                fresnel_schlick(_base, cosOH),
                _metallic
            );
            Color diffuse = _base * (_diffuseWeight * (1.0F - fresnel) / PI);
            return diffuse + reflectance * (d * g / (4.0F * _wo.z * cosI));
        }
        f32 denominator = (_wo + _eta * wi).norm_squared() * _wo.z * cosI;
        f32 btdf = d * g * cosOH * std::abs(wi.dot(*h)) / denominator;
        return _base * (_transmissionWeight * (1.0F - fresnel) * btdf);
    }

    /**
     * @brief Returns the probability density of sampling a direction in local
     * space.
     *
     * @param[in] wi The incident direction in local space.
     * @return The probability density (per solid angle).
     */
    constexpr f32 pdf_local(const Vec3& wi) const noexcept {
        if ((_wo.z <= 0.0F) || (wi.z == 0.0F)) {
            return 0.0F;
        }
        std::optional<Vec3> h = half_vector(wi);
        if (!h) {
            return 0.0F;
        }
        f32 pdfH = ggx_distribution(_alpha, h->z) * h->z;
        if (wi.z > 0.0F) {
            return _diffuseProbability * wi.z / PI
                + _specularProbability * pdfH / (4.0F * _wo.dot(*h));
        }
        f32 denominator = (_wo + _eta * wi).norm_squared();
        return _transmissionProbability * pdfH * _eta * _eta
            * std::abs(wi.dot(*h)) / denominator;
    }

    /**
     * @brief Samples a cosine-weighted direction on the upper hemisphere.
     *
     * @param[in] u1 A uniform random number in `[0.0F, 1.0F)`.
     * @param[in] u2 A uniform random number in `[0.0F, 1.0F)`.
     * @return A direction in local space with `pdf = cos(theta) / pi`.
     */
    static constexpr Vec3 sample_cosine_hemisphere(f32 u1, f32 u2) noexcept {
        f32 radius = std::sqrt(u1);
        f32 phi = 2.0F * PI * u2;
        return {
            .x = radius * std::cos(phi),
            .y = radius * std::sin(phi),
            .z = std::sqrt(std::max(0.0F, 1.0F - u1))
        };
    }

    /**
     * @brief Samples a microfacet normal proportional to `D(h) * cos(theta)`.
     *
     * @param[in] u1 A uniform random number in `[0.0F, 1.0F)`.
     * @param[in] u2 A uniform random number in `[0.0F, 1.0F)`.
     * @return A microfacet normal in local space.
     */
    constexpr Vec3 sample_half_vector(f32 u1, f32 u2) const noexcept {
        f32 cos2Theta = (1.0F - u1) / (1.0F + (_alpha * _alpha - 1.0F) * u1);
        f32 cosTheta = std::sqrt(cos2Theta);
        f32 sinTheta = std::sqrt(std::max(0.0F, 1.0F - cos2Theta));
        f32 phi = 2.0F * PI * u2;
        return {
            .x = sinTheta * std::cos(phi),
            .y = sinTheta * std::sin(phi),
            .z = cosTheta
        };
    }

public:

    /**
     * @brief Constructs a microfacet BSDF for a material.
     *
     * @param[in] material The material of the surface.
     * @param[in] normal   The surface normal (normalized).
     * @param[in] wo       The outgoing direction (normalized).
     * @param[in] eta      The index of refraction of the medium on the far side
     *                     of the surface divided by the index of refraction of
     *                     the medium `wo` lies in.
     *
     * @warning The behavior is undefined if `normal` or `wo` is not normalized,
     * or if `eta` is less than or equal to zero.
     */
    constexpr Bsdf(
        const Material& material,
        const Vec3& normal,
        const Vec3& wo,
        f32 eta
    ) noexcept
        : _frame(Frame::facing(normal, wo)),
          _wo(_frame.to_local(wo)),
          _base(material.base),
          _metallic(material.metallic),
          _alpha(std::max(material.roughness * material.roughness, MIN_ALPHA)),
          _eta(nudge_eta(eta)) {
        assert(std::abs(normal.norm_squared() - 1.0F) < 0.001F);
        assert(std::abs(wo.norm_squared() - 1.0F) < 0.001F);
        assert(eta > 0.0F);
        f32 dielectric = 1.0F - _metallic;
        _diffuseWeight = dielectric * (1.0F - material.transmission);
        _transmissionWeight = dielectric * material.transmission;
        f32 fresnel = fresnel_dielectric(_wo.z);
        Color metal = fresnel_schlick(_base, _wo.z);
        f32 passthrough = std::max(1.0F - fresnel, MIN_LOBE_WEIGHT);
        f32 diffuse = _diffuseWeight * passthrough;
        f32 transmission = _transmissionWeight * passthrough;
        f32 specular = std::max(
            dielectric * fresnel
                + _metallic * (metal.r + metal.g + metal.b) / 3.0F,
            MIN_LOBE_WEIGHT
        );
        f32 sum = diffuse + specular + transmission;
        _diffuseProbability = diffuse / sum;
        _specularProbability = specular / sum;
        _transmissionProbability = transmission / sum;
    }

    /**
     * @brief Evaluates this BSDF for an incident direction.
     *
     * @param[in] wi The incident direction (in world space, normalized).
     * @return The value of this BSDF.
     */
    constexpr Color eval(const Vec3& wi) const noexcept {
        return eval_local(_frame.to_local(wi));
    }

    /**
     * @brief Returns the probability density of sampling an incident direction.
     *
     * @param[in] wi The incident direction (in world space, normalized).
     * @return The probability density (per solid angle).
     */
    constexpr f32 pdf(const Vec3& wi) const noexcept {
        return pdf_local(_frame.to_local(wi));
    }

    /**
     * @brief Samples an incident direction.
     *
     * @param[in] u1 A uniform random number in `[0.0F, 1.0F)`.
     * @param[in] u2 A uniform random number in `[0.0F, 1.0F)`.
     * @param[in] u3 A uniform random number in `[0.0F, 1.0F)`.
     * @return The sample, or `std::nullopt` if the sample is invalid.
     */
    constexpr std::optional<BsdfSample> sample(
        f32 u1,
        f32 u2,
        f32 u3
    ) const noexcept {
        if (_wo.z <= 0.0F) {
            return std::nullopt;
        }
        bool transmitted = u1 >= _diffuseProbability + _specularProbability;
        std::optional<Vec3> wi;
        if (u1 < _diffuseProbability) {
            wi = sample_cosine_hemisphere(u2, u3);
        } else if (!transmitted) {
            wi = _wo.reflect(sample_half_vector(u2, u3));
        } else {
            wi = (-_wo).refract(sample_half_vector(u2, u3), 1.0F / _eta);
        }
        if (!wi || (transmitted ? (wi->z >= 0.0F) : (wi->z <= 0.0F))) {
            return std::nullopt;
        }
        f32 pdf = pdf_local(*wi);
        if (pdf <= 0.0F) {
            return std::nullopt;
        }
        return BsdfSample {
            .direction = _frame.to_world(*wi),
            .weight = eval_local(*wi) * (std::abs(wi->z) / pdf),
            .pdf = pdf,
            .transmitted = transmitted
        };
    }

};

}

#endif
