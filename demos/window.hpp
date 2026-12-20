#ifndef CGX_DEMOS_WINDOW_HPP
#define CGX_DEMOS_WINDOW_HPP

#include <SDL3/SDL.h>
#include <algorithm>
#include <cassert>
#include <memory>
#include "cgx/framebuffer.hpp"
#include "cgx/types.hpp"
#include "sdl.hpp"

namespace cgx::demos {

/** @brief A thin wrapper around an SDL window. */
class Window final {
private:

    /** @brief The underlying SDL window. */
    std::unique_ptr<SDL_Window, SdlDeleter> _window;

    /** @brief The renderer used to draw to the window. */
    std::unique_ptr<SDL_Renderer, SdlDeleter> _renderer;

    /** @brief The texture to draw to the window. */
    std::unique_ptr<SDL_Texture, SdlDeleter> _texture;

public:

    /**
     * @brief Constructs a window with the specified properties.
     *
     * @param[in] title             The title of the window.
     * @param[in] width             The width of the window.
     * @param[in] height            The height of the window.
     * @param[in] flags             Optional window flags (see
     *                              `SDL_CreateWindow()`).
     * @param[in] vsync             Whether to enable VSync.
     * @param[in] relativeMouseMode Whether to enable relative mouse mode.
     *
     * @throws `SdlError` Thrown when an SDL operation fails.
     *
     * @warning The behavior is undefined if `width` or `height` is negative.
     */
    Window(
        const std::string& title,
        int width,
        int height,
        u64 flags = 0,
        bool vsync = true,
        bool relativeMouse = true
    ) {
        assert(width >= 0);
        assert(height >= 0);
        SDL_Window* window;
        SDL_Renderer* renderer;
        SdlContext::check(
            SDL_CreateWindowAndRenderer(
                title.c_str(),
                width,
                height,
                flags,
                &window,
                &renderer
            )
        );
        _window.reset(window);
        _renderer.reset(renderer);
        SdlContext::check(
            SDL_SetRenderVSync(
                _renderer.get(),
                vsync ? 1 : SDL_RENDERER_VSYNC_DISABLED
            )
        );
        SdlContext::check(
            SDL_SetWindowRelativeMouseMode(_window.get(), relativeMouse)
        );
        SDL_Texture* texture = SDL_CreateTexture(
            _renderer.get(),
            SDL_PIXELFORMAT_RGB24,
            SDL_TEXTUREACCESS_STREAMING,
            width,
            height
        );
        SdlContext::check(texture);
        _texture.reset(texture);
    }

    /**
     * @brief Draws a framebuffer to this window.
     *
     * @param[in] framebuffer The framebuffer to draw.
     * @throws `SdlError` Thrown when an SDL operation fails.
     *
     * @warning The behavior is undefined if the dimensions of `framebuffer` do
     * not match this window.
     */
    void draw(const Framebuffer& framebuffer) {
        int width;
        int height;
        SdlContext::check(SDL_GetWindowSize(_window.get(), &width, &height));
        assert(width == framebuffer.width());
        assert(height == framebuffer.height());
        void* ptr;
        int pitch;
        SdlContext::check(
            SDL_LockTexture(_texture.get(), nullptr, &ptr, &pitch)
        );
        std::span<Pixel> pixels(static_cast<Pixel*>(ptr), width * height);
        std::ranges::copy(framebuffer.pixels(), pixels.begin());
        SDL_UnlockTexture(_texture.get());
        SdlContext::check(SDL_RenderClear(_renderer.get()));
        SdlContext::check(
            SDL_RenderTexture(_renderer.get(), _texture.get(), nullptr, nullptr)
        );
        SdlContext::check(SDL_RenderPresent(_renderer.get()));
    }

    /**
     * @brief Sets the title of this window.
     *
     * @param[in] title The new title.
     *
     * @throws `SdlError` Thrown when an SDL operation fails.
     */
    void set_title(const std::string& title) {
        SdlContext::check(SDL_SetWindowTitle(_window.get(), title.c_str()));
    }

};

}

#endif
