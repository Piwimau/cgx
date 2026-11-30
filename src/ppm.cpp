#include <cassert>
#include <cerrno>
#include <cstdio>
#include <format>
#include <memory>
#include <print>
#include <system_error>
#include "cgx/ppm.hpp"

namespace cgx {

/** @brief A deleter for `std::FILE` handles. */
struct FileDeleter {

    /**
     * @brief Closes an `std::FILE` handle.
     *
     * @param[in, out] file The handle to close.
     *
     * @warning The behavior is undefined if `file` is `nullptr`.
     */
    void operator()(std::FILE* file) const {
        assert(file);
        std::fclose(file);
    }

};

CGX_API void write_ppm(
    const std::string& path,
    std::span<const Pixel> pixels,
    isize width,
    isize height
) {
    assert(width >= 0);
    assert(height >= 0);
    assert(std::ssize(pixels) == width * height);
    std::unique_ptr<std::FILE, FileDeleter> file(
        std::fopen(path.c_str(), "wb")
    );
    if (!file) {
        int code = errno;
        throw std::system_error(
            code,
            std::generic_category(),
            std::format("Failed to open '{}'.", path)
        );
    }
    std::println(file.get(), "P6\n{} {}\n255", width, height);
    usize n = std::fwrite(
        pixels.data(),
        sizeof(Pixel),
        pixels.size(),
        file.get()
    );
    if (n != pixels.size()) {
        int code = errno;
        throw std::system_error(
            code,
            std::generic_category(),
            std::format("Failed to write to '{}'.", path)
        );
    }
}

}
