#ifndef CGX_ACCUMULATOR_HPP
#define CGX_ACCUMULATOR_HPP

#include <algorithm>
#include <cassert>
#include <span>
#include <vector>
#include "cgx/color.hpp"
#include "cgx/framebuffer.hpp"
#include "cgx/pixel.hpp"
#include "cgx/types.hpp"

namespace cgx {

/** @brief A buffer that accumulates radiance samples. */
class Accumulator final {
private:

    /** @brief The accumulated samples. */
    std::vector<Color> _samples;

    /** @brief The number of pixels in each row. */
    isize _width;

    /** @brief The number of pixels in each column. */
    isize _height;

    /** @brief The number of completed passes. */
    isize _passes = 0;

    /**
     * @brief Creates a buffer with a specified width and height.
     *
     * @param[in] width  The number of pixels in each row.
     * @param[in] height The number of pixels in each column.
     * @return A buffer with the specified width and height.
     *
     * @warning The behavior is undefined if `width` or `height` is negative.
     */
    static constexpr std::vector<Color> make_buffer(isize width, isize height) {
        assert(width >= 0);
        assert(height >= 0);
        return std::vector<Color>(width * height, Color::splat(0.0F));
    }

public:

    /**
     * @brief Constructs an accumulator with a specified width and height.
     *
     * @param[in] width  The number of pixels in each row.
     * @param[in] height The number of pixels in each column.
     *
     * @warning The behavior is undefined if `width` or `height` is negative.
     */
    constexpr Accumulator(isize width, isize height)
        : _samples(make_buffer(width, height)),
          _width(width),
          _height(height) { }

    /**
     * @brief Returns a row with a specified index.
     *
     * @param[in] row The index of the row.
     * @return The row with the specified index.
     *
     * @warning The behavior is undefined if `row` is negative or greater than
     * or equal to `height()`.
     */
    constexpr std::span<const Color> operator[](isize row) const noexcept {
        assert((row >= 0) && (row < _height));
        return std::span<const Color>(_samples.begin() + row * _width, _width);
    }

    /**
     * @brief Returns a row with a specified index.
     *
     * @param[in] row The index of the row.
     * @return The row with the specified index.
     *
     * @warning The behavior is undefined if `row` is negative or greater than
     * or equal to `height()`.
     */
    constexpr std::span<Color> operator[](isize row) noexcept {
        assert((row >= 0) && (row < _height));
        return std::span<Color>(_samples.begin() + row * _width, _width);
    }

    /**
     * @brief Returns the accumulated samples.
     *
     * @return The accumulated samples.
     */
    constexpr std::span<const Color> samples() const noexcept {
        return _samples;
    }

    /**
     * @brief Returns the accumulated samples.
     *
     * @return The accumulated samples.
     */
    constexpr std::span<Color> samples() noexcept {
        return _samples;
    }

    /**
     * @brief Returns the number of pixels in each row.
     *
     * @return The number of pixels in each row.
     */
    constexpr isize width() const noexcept {
        return _width;
    }

    /**
     * @brief Returns the number of pixels in each column.
     *
     * @return The number of pixels in each column.
     */
    constexpr isize height() const noexcept {
        return _height;
    }

    /**
     * @brief Returns the number of completed passes.
     *
     * @return The number of completed passes.
     */
    constexpr isize passes() const noexcept {
        return _passes;
    }

    /** @brief Marks the current pass as completed. */
    constexpr void finish_pass() noexcept {
        _passes++;
    }

    /** @brief Resets the accumulated samples and completed passes. */
    constexpr void reset() noexcept {
        std::ranges::fill(_samples, Color::splat(0.0F));
        _passes = 0;
    }

    /**
     * @brief Writes the averaged, sRGB-converted samples to a framebuffer.
     *
     * @param[out] framebuffer The framebuffer to fill.
     *
     * @warning The behavior is undefined if the dimensions of `framebuffer`
     * do not match this accumulator.
     */
    constexpr void resolve(Framebuffer& framebuffer) const noexcept {
        assert(framebuffer.width() == _width);
        assert(framebuffer.height() == _height);
        std::span<Pixel> pixels = framebuffer.pixels();
        if (_passes == 0) {
            std::ranges::fill(pixels, Pixel::splat(0));
            return;
        }
        f32 scale = 1.0F / static_cast<f32>(_passes);
        for (isize i = 0; i < _width * _height; i++) {
            Color color = (_samples[i] * scale).clamp(0.0F, 1.0F).to_srgb();
            pixels[i] = Pixel::from_color(color);
        }
    }

};

}

#endif
