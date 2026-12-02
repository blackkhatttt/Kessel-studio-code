#include <kryon/platform/window.hpp>

#include <memory>
#include <string>
#include <utility>

#if defined(KRYON_ENGINE_HAS_SDL2)
#include <SDL.h>
#endif

namespace kryon {

#if defined(KRYON_ENGINE_HAS_SDL2)
namespace {
std::uint32_t gActiveWindowCount = 0;
}
#endif

struct Window::Impl {
#if defined(KRYON_ENGINE_HAS_SDL2)
    SDL_Window* window{nullptr};
    std::uint32_t windowId{0};
#endif
    std::uint32_t width{0};
    std::uint32_t height{0};
    bool shouldClose{true};
};

Window::Window(std::unique_ptr<Impl> implementation) noexcept
    : implementation_(std::move(implementation)) {}

Window::~Window() {
    Close();
}

Window::Window(Window&& other) noexcept = default;

Window& Window::operator=(Window&& other) noexcept {
    if (this != &other) {
        Close();
        implementation_ = std::move(other.implementation_);
    }
    return *this;
}

WindowResult Window::Create(
    const WindowCreateInfo& createInfo,
    Window& window) noexcept {
    if (createInfo.title.empty() || createInfo.width == 0 || createInfo.height == 0) {
        return WindowResult::InvalidArgument;
    }

#if defined(KRYON_ENGINE_HAS_SDL2)
    const bool initializedVideo = (SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO) != 0;
    if (!initializedVideo && SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        return WindowResult::InitializationFailed;
    }

    try {
        auto implementation = std::make_unique<Impl>();
        std::string title(createInfo.title);

        std::uint32_t flags = SDL_WINDOW_SHOWN;
        if (createInfo.resizable) {
            flags |= SDL_WINDOW_RESIZABLE;
        }
        if (createInfo.highDpi) {
            flags |= SDL_WINDOW_ALLOW_HIGHDPI;
        }
        if (createInfo.vulkan) {
            flags |= SDL_WINDOW_VULKAN;
        }

        implementation->window = SDL_CreateWindow(
            title.c_str(),
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            static_cast<int>(createInfo.width),
            static_cast<int>(createInfo.height),
            flags);

        if (implementation->window == nullptr) {
            if (gActiveWindowCount == 0) {
                SDL_QuitSubSystem(SDL_INIT_VIDEO);
            }
            return WindowResult::InitializationFailed;
        }

        implementation->windowId = SDL_GetWindowID(implementation->window);
        implementation->width = createInfo.width;
        implementation->height = createInfo.height;
        implementation->shouldClose = false;
        ++gActiveWindowCount;

        window = Window(std::move(implementation));
        return WindowResult::Success;
    } catch (...) {
        if (gActiveWindowCount == 0) {
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
        }
        return WindowResult::InitializationFailed;
    }
#else
    (void)window;
    return WindowResult::PlatformUnavailable;
#endif
}

void Window::Close() noexcept {
    if (!implementation_) {
        return;
    }

#if defined(KRYON_ENGINE_HAS_SDL2)
    if (implementation_->window != nullptr) {
        SDL_DestroyWindow(implementation_->window);
        implementation_->window = nullptr;
        if (gActiveWindowCount > 0) {
            --gActiveWindowCount;
        }
        if (gActiveWindowCount == 0) {
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
        }
    }
#endif
    implementation_.reset();
}

void Window::PollEvents() noexcept {
#if defined(KRYON_ENGINE_HAS_SDL2)
    if (!implementation_ || implementation_->window == nullptr) {
        return;
    }

    SDL_Event event{};
    while (SDL_PollEvent(&event) != 0) {
        if (event.type == SDL_QUIT) {
            implementation_->shouldClose = true;
        } else if (event.type == SDL_WINDOWEVENT &&
                   event.window.windowID == implementation_->windowId) {
            if (event.window.event == SDL_WINDOWEVENT_CLOSE) {
                implementation_->shouldClose = true;
            } else if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                implementation_->width = static_cast<std::uint32_t>(event.window.data1);
                implementation_->height = static_cast<std::uint32_t>(event.window.data2);
            }
        }
    }
#endif
}

void Window::RequestClose() noexcept {
    if (implementation_) {
        implementation_->shouldClose = true;
    }
}

bool Window::IsOpen() const noexcept {
    if (!implementation_ || implementation_->shouldClose) {
        return false;
    }
#if defined(KRYON_ENGINE_HAS_SDL2)
    return implementation_->window != nullptr;
#else
    return false;
#endif
}

bool Window::ShouldClose() const noexcept {
    return !implementation_ || implementation_->shouldClose;
}

std::uint32_t Window::GetWidth() const noexcept {
    return implementation_ ? implementation_->width : 0;
}

std::uint32_t Window::GetHeight() const noexcept {
    return implementation_ ? implementation_->height : 0;
}

void* Window::GetNativeHandle() const noexcept {
#if defined(KRYON_ENGINE_HAS_SDL2)
    return implementation_ ? implementation_->window : nullptr;
#else
    return nullptr;
#endif
}

const char* ToString(WindowResult result) noexcept {
    switch (result) {
        case WindowResult::Success: return "Success";
        case WindowResult::InvalidArgument: return "InvalidArgument";
        case WindowResult::PlatformUnavailable: return "PlatformUnavailable";
        case WindowResult::InitializationFailed: return "InitializationFailed";
        default: return "Unknown";
    }
}

} // namespace kryon
