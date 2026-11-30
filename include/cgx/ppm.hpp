#ifndef CGX_PPM_HPP
#define CGX_PPM_HPP

#include <span>
#include <string>
#include "cgx/api.hpp"
#include "cgx/pixel.hpp"
#include "cgx/types.hpp"

namespace cgx {

/**
 * @brief Writes a Portable Pixmap (PPM) image to a specified path.
 *
 * @param[in] path   The path to write the image to.
 * @param[in] pixels The pixels of the image.
 * @param[in] width  The number of pixels in each row.
 * @param[in] height The number of pixels in each column.
 * @throws `std::system_error` Thrown when the image cannot be opened or written
 * to.
 *
 * @warning The behavior is undefined if `width` or `height` is negative, or if
 * the size of `pixels` is not equal to `width * height`.
 *
 * @note If the image already exists, its content is overwritten.
 */
CGX_API void write_ppm(
    const std::string& path,
    std::span<const Pixel> pixels,
    isize width,
    isize height
);

}

#endif
