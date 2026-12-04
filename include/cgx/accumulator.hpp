#ifndef CGX_ACCUMULATOR_HPP
#define CGX_ACCUMULATOR_HPP

#include <algorithm>
#include <cassert>
#include <future>
#include <span>
#include <vector>
#include "cgx/color.hpp"
#include "cgx/framebuffer.hpp"
#include "cgx/pixel.hpp"
#include "cgx/thread-pool.hpp"
#include "cgx/types.hpp"

namespace cgx {

/** @brief A buffer that accumulates radiance samples. */
class Accumulator final {
private:

    /** @brief A lookup table for mapping linear values to sRGB values. */
    class LinearToSrgbLut final {
    private:

        /** @brief The size of the lookup table. */
        static constexpr isize SIZE = 4096;

        /** @brief The sRGB values. */
        std::array<u8, SIZE> _values;

    public:

        /**
         * @brief Constructs a lookup table for mapping linear values to sRGB
         * values.
         */
        constexpr LinearToSrgbLut() noexcept {
            for (isize i = 0; i < SIZE; i++) {
                f32 linear = static_cast<f32>(i) / static_cast<f32>(SIZE - 1);
                f32 srgb = Color::to_srgb(linear);
                _values[i] = static_cast<u8>(srgb * 255.0F + 0.5F);
            }
        }

        /**
         * @brief Returns the sRGB value for a specified linear value.
         *
         * @param[in] linear The linear value.
         * @return The sRGB value for the specified linear value.
         */
        constexpr u8 operator[](f32 linear) const noexcept {
            isize index = static_cast<isize>(
                linear * static_cast<f32>(SIZE - 1) + 0.5F
            );
            return _values[index];
        }

    };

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
     * @param[in, out] threadPool  A thread pool for acceleration.
     * @param[out]     framebuffer The framebuffer to fill.
     *
     * @warning The behavior is undefined if the dimensions of `framebuffer`
     * do not match this accumulator.
     */
    constexpr void resolve(
        ThreadPool& threadPool,
        Framebuffer& framebuffer
    ) const noexcept {
        assert(framebuffer.width() == _width);
        assert(framebuffer.height() == _height);
        if (_passes == 0) {
            std::ranges::fill(framebuffer.pixels(), Pixel::splat(0));
            return;
        }
        f32 scale = 1.0F / static_cast<f32>(_passes);
        std::vector<std::future<void>> tasks;
        for (isize y = 0; y < _height; y++) {
            static const LinearToSrgbLut LINEAR_TO_SRGB;
            auto resolve_row = [&, y]() {
                for (isize x = 0; x < _width; x++) {
                    Color average = (*this)[y][x] * scale;
                    Color linear = average.clamp(0.0F, 1.0F);
                    framebuffer[y][x] = {
                        .r = LINEAR_TO_SRGB[linear.r],
                        .g = LINEAR_TO_SRGB[linear.g],
                        .b = LINEAR_TO_SRGB[linear.b]
                    };
                }
            };
            tasks.emplace_back(threadPool.submit(std::move(resolve_row)));
        }
        for (const std::future<void>& task : tasks) {
            task.wait();
        }
        for (std::future<void>& task : tasks) {
            task.get();
        }
    }

};

}

#endif
