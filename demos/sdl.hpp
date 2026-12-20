#ifndef CGX_DEMOS_SDL_HPP
#define CGX_DEMOS_SDL_HPP

#include <SDL3/SDL.h>
#include <concepts>
#include <stdexcept>

namespace cgx::demos {

/** @brief An error thrown when an SDL operation fails. */
class SdlError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

/** @brief An SDL context. */
struct SdlContext {

    /** @brief Constructs an SDL context. */
    SdlContext() {
        check(SDL_Init(SDL_INIT_VIDEO));
    }

    SdlContext(const SdlContext&) = delete;

    SdlContext& operator=(const SdlContext&) = delete;

    /**
     * @brief Checks the result of an SDL operation.
     *
     * @tparam T The type of the result.
     * @param[in] result The result of the operation.
     * @throws `SdlError` Thrown when the operation failed.
     */
    template<typename T>
    requires std::convertible_to<T, bool>
    static void check(T&& result) {
        if (!result) {
            throw SdlError(SDL_GetError());
        }
    }

    /** @brief Destructs this SDL context. */
    ~SdlContext() {
        SDL_Quit();
    }

};

/** @brief A deleter for SDL resources. */
struct SdlDeleter {

    /**
     * @brief Deletes an `SDL_Window`.
     *
     * @param[in, out] window The window to delete.
     */
    void operator()(SDL_Window* window) const noexcept {
        SDL_DestroyWindow(window);
    }

    /**
     * @brief Deletes an `SDL_Renderer`.
     *
     * @param[in, out] renderer The renderer to delete.
     */
    void operator()(SDL_Renderer* renderer) const noexcept {
        SDL_DestroyRenderer(renderer);
    }

    /**
     * @brief Deletes an `SDL_Texture`.
     *
     * @param[in, out] texture The texture to delete.
     */
    void operator()(SDL_Texture* texture) const noexcept {
        SDL_DestroyTexture(texture);
    }

};

}

#endif
