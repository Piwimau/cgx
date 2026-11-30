#ifndef CGX_FRAMEBUFFER_HPP
#define CGX_FRAMEBUFFER_HPP

#include <cassert>
#include <span>
#include <vector>
#include "cgx/pixel.hpp"
#include "cgx/types.hpp"

namespace cgx {

/** @brief A buffer that stores the pixels of a single frame. */
class Framebuffer final {
private:

    /** @brief The pixels of the frame. */
    std::vector<Pixel> _pixels;

    /** @brief The number of pixels in each row. */
    isize _width;

    /** @brief The number of pixels in each column. */
    isize _height;

    /**
     * @brief Creates a buffer with a specified width and height.
     *
     * @param[in] width  The number of pixels in each row.
     * @param[in] height The number of pixels in each column.
     * @return A buffer with the specified width and height.
     *
     * @warning The behavior is undefined if `width` or `height` is negative.
     */
    static constexpr std::vector<Pixel> make_buffer(isize width, isize height) {
        assert(width >= 0);
        assert(height >= 0);
        return std::vector<Pixel>(width * height, { .r = 0, .g = 0, .b = 0 });
    }

public:

    /**
     * @brief Constructs a framebuffer with a specified width and height.
     *
     * @param[in] width  The number of pixels in each row.
     * @param[in] height The number of pixels in each column.
     *
     * @warning The behavior is undefined if `width` or `height` is negative.
     */
    constexpr Framebuffer(isize width, isize height)
        : _pixels(make_buffer(width, height)),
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
    constexpr std::span<const Pixel> operator[](isize row) const noexcept {
        assert((row >= 0) && (row < _height));
        return std::span<const Pixel>(_pixels.begin() + row * _width, _width);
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
    constexpr std::span<Pixel> operator[](isize row) noexcept {
        assert((row >= 0) && (row < _height));
        return std::span<Pixel>(_pixels.begin() + row * _width, _width);
    }

    /**
     * @brief Returns the pixels of the frame.
     *
     * @return The pixels of the frame.
     */
    constexpr std::span<const Pixel> pixels() const noexcept {
        return _pixels;
    }

    /**
     * @brief Returns the pixels of the frame.
     *
     * @return The pixels of the frame.
     */
    constexpr std::span<Pixel> pixels() noexcept {
        return _pixels;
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

};

}

#endif
