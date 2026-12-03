#ifndef CGX_CAMERA_HPP
#define CGX_CAMERA_HPP

#include <algorithm>
#include <cassert>
#include <cmath>
#include "cgx/mat3.hpp"
#include "cgx/types.hpp"
#include "cgx/util.hpp"
#include "cgx/vec3.hpp"

namespace cgx {

/** @brief A coordinate space. */
enum class Space {

    /** @brief Indicates that coordinates are in view space. */
    VIEW,

    /** @brief Indicates that coordinates are in world space. */
    WORLD

};

/** @brief An adjustable camera. */
class Camera final {
public:

    /** @brief The default position (in world space). */
    static constexpr Vec3 DEFAULT_POSITION = Vec3::splat(0.0F);

    /** @brief The default viewing direction (in world space). */
    static constexpr Vec3 DEFAULT_DIRECTION = { 0.0F, 0.0F, -1.0F };

    /** @brief The default minimum pitch angle (in radians). */
    static constexpr f32 DEFAULT_MIN_PITCH = cgx::radians(-89.9F);

    /** @brief The default maximum pitch angle (in radians). */
    static constexpr f32 DEFAULT_MAX_PITCH = cgx::radians(89.9F);

    /** @brief The default vertical field of view (in radians). */
    static constexpr f32 DEFAULT_FOV = cgx::radians(60.0F);

    /** @brief The default minimum vertical field of view (in radians). */
    static constexpr f32 DEFAULT_MIN_FOV = cgx::radians(0.01F);

    /** @brief The default maximum vertical field of view (in radians). */
    static constexpr f32 DEFAULT_MAX_FOV = cgx::radians(179.9F);

    /** @brief A builder for a camera. */
    class Builder final {
    private:

        /** @brief The position (in world space). */
        Vec3 _position = DEFAULT_POSITION;

        /** @brief The viewing direction (in world space). */
        Vec3 _direction = DEFAULT_DIRECTION;

        /** @brief The minimum pitch angle (in radians). */
        f32 _minPitch = DEFAULT_MIN_PITCH;

        /** @brief The maximum pitch angle (in radians). */
        f32 _maxPitch = DEFAULT_MAX_PITCH;

        /** @brief The vertical field of view (in radians). */
        f32 _fov = DEFAULT_FOV;

        /** @brief The minimum vertical field of view (in radians). */
        f32 _minFov = DEFAULT_MIN_FOV;

        /** @brief The maximum vertical field of view (in radians). */
        f32 _maxFov = DEFAULT_MAX_FOV;

    public:

        /**
         * @brief Sets the position (in world space).
         *
         * @param[in] position The position (in world space).
         * @return A reference to this builder.
         */
        constexpr Builder& set_position(const Vec3& position) noexcept {
            _position = position;
            return *this;
        }

        /**
         * @brief Sets the viewing direction (in world space).
         *
         * @param[in] direction The viewing direction (in world space).
         * @return A reference to this builder.
         *
         * @warning The behavior is undefined if `direction` has a norm of zero.
         */
        constexpr Builder& set_direction(const Vec3& direction) noexcept {
            assert(direction.norm() > 0.0F);
            _direction = direction;
            return *this;
        }

        /**
         * @brief Sets the minimum and maximum pitch angles (in radians).
         *
         * @param[in] minPitch The minimum pitch angle (in radians).
         * @param[in] maxPitch The maximum pitch angle (in radians).
         * @return A reference to this builder.
         *
         * @warning The behavior is undefined if `minPitch` is less than or
         * equal to `cgx::radians(-90.0F)`, if `maxPitch` is greater than or
         * equal to `cgx::radians(90.0F)`, or if `minPitch` is greater than
         * `maxPitch`.
         */
        constexpr Builder& set_pitch_limits(
            f32 minPitch,
            f32 maxPitch
        ) noexcept {
            assert(
                (minPitch > cgx::radians(-90.0F))
                    && (maxPitch < cgx::radians(90.0F))
            );
            assert(minPitch <= maxPitch);
            _minPitch = minPitch;
            _maxPitch = maxPitch;
            return *this;
        }

        /**
         * @brief Sets the vertical field of view (in radians).
         *
         * @param[in] fov The vertical field of view (in radians).
         * @return A reference to this builder.
         */
        constexpr Builder& set_fov(f32 fov) noexcept {
            _fov = fov;
            return *this;
        }

        /**
         * @brief Sets the minimum and maximum vertical field of view (in
         * radians).
         *
         * @param[in] minFov The minimum vertical field of view (in radians).
         * @param[in] maxFov The maximum vertical field of view (in radians).
         * @return A reference to this builder.
         *
         * @warning The behavior is undefined if `minFov` is less than or equal
         * to `0.0F`, if `maxFov` is greater than or equal to
         * `cgx::radians(180.0F)`, or if `minFov` is greater than `maxFov`.
         */
        constexpr Builder& set_fov_limits(f32 minFov, f32 maxFov) noexcept {
            assert((minFov > 0.0F) && (maxFov < cgx::radians(180.0F)));
            assert(minFov <= maxFov);
            _minFov = minFov;
            _maxFov = maxFov;
            return *this;
        }

        /**
         * @brief Returns a camera with the specified properties.
         *
         * @return A camera with the specified properties.
         */
        constexpr Camera build() const noexcept {
            Camera camera(
                _position,
                0.0F,
                std::clamp(0.0F, _minPitch, _maxPitch),
                _minPitch,
                _maxPitch,
                std::clamp(_fov, _minFov, _maxFov),
                _minFov,
                _maxFov
            );
            camera.look(_direction);
            return camera;
        }

    };

private:

    /** @brief The position (in world space). */
    Vec3 _position;

    /** @brief The yaw angle (in radians). */
    f32 _yaw;

    /** @brief The pitch angle (in radians). */
    f32 _pitch;

    /** @brief The minimum pitch angle (in radians). */
    f32 _minPitch;

    /** @brief The maximum pitch angle (in radians). */
    f32 _maxPitch;

    /** @brief The vertical field of view (in radians). */
    f32 _fov;

    /** @brief The minimum vertical field of view (in radians). */
    f32 _minFov;

    /** @brief The maximum vertical field of view (in radians). */
    f32 _maxFov;

    /**
     * @brief Constructs a camera with the specified properties.
     *
     * @param[in] position The position (in world space).
     * @param[in] yaw      The yaw angle (in radians).
     * @param[in] pitch    The pitch angle (in radians).
     * @param[in] minPitch The minimum pitch angle (in radians).
     * @param[in] maxPitch The maximum pitch angle (in radians).
     * @param[in] fov      The vertical field of view (in radians).
     * @param[in] minFov   The minimum vertical field of view (in radians).
     * @param[in] maxFov   The maximum vertical field of view (in radians).
     */
    constexpr Camera(
        const Vec3& position,
        f32 yaw,
        f32 pitch,
        f32 minPitch,
        f32 maxPitch,
        f32 fov,
        f32 minFov,
        f32 maxFov
    ) noexcept
        : _position(position),
          _yaw(yaw),
          _pitch(pitch),
          _minPitch(minPitch),
          _maxPitch(maxPitch),
          _fov(fov),
          _minFov(minFov),
          _maxFov(maxFov) { }

    /**
     * @brief Sets the orientation using yaw and pitch angles.
     *
     * @param[in] yaw   The yaw angle (in radians).
     * @param[in] pitch The pitch angle (in radians).
     *
     * @warning The behavior is undefined if `yaw` or `pitch` is not finite.
     */
    constexpr void set_orientation(f32 yaw, f32 pitch) noexcept {
        assert(std::isfinite(yaw) && std::isfinite(pitch));
        _yaw = yaw;
        _pitch = std::clamp(pitch, _minPitch, _maxPitch);
    }

public:

    /**
     * @brief Returns a builder for a camera.
     *
     * @return A builder for a camera.
     */
    static constexpr Builder builder() noexcept {
        return Builder();
    }

    /**
     * @brief Returns the position (in world space).
     *
     * @return The position (in world space).
     */
    constexpr const Vec3& position() const noexcept {
        return _position;
    }

    /**
     * @brief Sets the position (in world space).
     *
     * @param[in] position The position (in world space).
     */
    constexpr void set_position(const Vec3& position) noexcept {
        _position = position;
    }

    /**
     * @brief Adjusts the position by a delta.
     *
     * @param[in] delta The change in position.
     * @param[in] space The coordinate space of the change.
     */
    constexpr void adjust_position(
        const Vec3& delta,
        Space space = Space::VIEW
    ) noexcept {
        _position += (space == Space::VIEW)
            ? right() * delta.x + up() * delta.y - forward() * delta.z
            : delta;
    }

    /**
     * @brief Returns the orientation (in world space).
     *
     * @return The orientation (in world space).
     */
    constexpr Mat3 orientation() const noexcept {
        Vec3 r = right();
        Vec3 u = up();
        Vec3 f = forward();
        return {
            r.x, u.x, -f.x,
            r.y, u.y, -f.y,
            r.z, u.z, -f.z
        };
    }

    /**
     * @brief Returns the forward axis (in world space).
     *
     * @return The forward axis (in world space).
     */
    constexpr Vec3 forward() const noexcept {
        f32 cp = std::cos(_pitch);
        f32 sp = std::sin(_pitch);
        f32 cy = std::cos(_yaw);
        f32 sy = std::sin(_yaw);
        return { .x = -cp * sy, .y = sp, .z = -cp * cy };
    }

    /**
     * @brief Returns the right axis (in world space).
     *
     * @return The right axis (in world space).
     */
    constexpr Vec3 right() const noexcept {
        return { .x = std::cos(_yaw), .y = 0.0F, .z = -std::sin(_yaw) };
    }

    /**
     * @brief Returns the up axis (in world space).
     *
     * @return The up axis (in world space).
     */
    constexpr Vec3 up() const noexcept {
        f32 cp = std::cos(_pitch);
        f32 sp = std::sin(_pitch);
        f32 cy = std::cos(_yaw);
        f32 sy = std::sin(_yaw);
        return { .x = sp * sy, .y = cp, .z = sp * cy };
    }

    /**
     * @brief Returns the yaw angle (in radians).
     *
     * @return The yaw angle (in radians).
     */
    constexpr f32 yaw() const noexcept {
        return _yaw;
    }

    /**
     * @brief Sets the yaw angle (in radians).
     *
     * @param[in] yaw The yaw angle (in radians).
     */
    constexpr void set_yaw(f32 yaw) noexcept {
        set_orientation(yaw, _pitch);
    }

    /**
     * @brief Adjusts the yaw angle by a delta (in radians).
     *
     * @param[in] delta The change in yaw angle (in radians).
     */
    constexpr void adjust_yaw(f32 delta) noexcept {
        set_orientation(_yaw + delta, _pitch);
    }

    /**
     * @brief Returns the pitch angle (in radians).
     *
     * @return The pitch angle (in radians).
     */
    constexpr f32 pitch() const noexcept {
        return _pitch;
    }

    /**
     * @brief Returns the minimum pitch angle (in radians).
     *
     * @return The minimum pitch angle (in radians).
     */
    constexpr f32 min_pitch() const noexcept {
        return _minPitch;
    }

    /**
     * @brief Returns the maximum pitch angle (in radians).
     *
     * @return The maximum pitch angle (in radians).
     */
    constexpr f32 max_pitch() const noexcept {
        return _maxPitch;
    }

    /**
     * @brief Sets the pitch angle (in radians).
     *
     * @param[in] pitch The pitch angle (in radians).
     */
    constexpr void set_pitch(f32 pitch) noexcept {
        set_orientation(_yaw, pitch);
    }

    /**
     * @brief Adjusts the pitch angle by a delta (in radians).
     *
     * @param[in] delta The change in pitch angle (in radians).
     */
    constexpr void adjust_pitch(f32 delta) noexcept {
        set_orientation(_yaw, _pitch + delta);
    }

    /**
     * @brief Sets the viewing direction (in world space).
     *
     * @param[in] direction The viewing direction (in world space).
     *
     * @warning The behavior is undefined if `direction` has a norm of zero.
     */
    constexpr void look(const Vec3& direction) noexcept {
        assert(direction.norm() > 0.0F);
        Vec3 f = direction.normalize();
        f32 yaw = std::atan2(-f.x, -f.z);
        f32 pitch = std::asin(std::clamp(f.y, -1.0F, 1.0F));
        set_orientation(yaw, pitch);
    }

    /**
     * @brief Returns the vertical field of view (in radians).
     *
     * @return The vertical field of view (in radians).
     */
    constexpr f32 fov() const noexcept {
        return _fov;
    }

    /**
     * @brief Returns the minimum vertical field of view (in radians).
     *
     * @return The minimum vertical field of view (in radians).
     */
    constexpr f32 min_fov() const noexcept {
        return _minFov;
    }

    /**
     * @brief Returns the maximum vertical field of view (in radians).
     *
     * @return The maximum vertical field of view (in radians).
     */
    constexpr f32 max_fov() const noexcept {
        return _maxFov;
    }

    /**
     * @brief Sets the vertical field of view (in radians).
     *
     * @param[in] fov The vertical field of view (in radians).
     *
     * @warning The behavior is undefined if `fov` is not finite.
     */
    constexpr void set_fov(f32 fov) noexcept {
        assert(std::isfinite(fov));
        _fov = std::clamp(fov, _minFov, _maxFov);
    }

    /**
     * @brief Adjusts the vertical field of view by a delta (in radians).
     *
     * @param[in] delta The change in vertical field of view (in radians).
     */
    constexpr void adjust_fov(f32 delta) noexcept {
        set_fov(_fov + delta);
    }

};

}

#endif
