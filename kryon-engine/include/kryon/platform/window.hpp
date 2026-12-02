#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

namespace kryon {

enum class WindowResult : std::uint8_t {
    Success,
    InvalidArgument,
    PlatformUnavailable,
    InitializationFailed
};

struct WindowCreateInfo {
    std::string_view title{"Kryon Engine"};
    std::uint32_t width{1280};
    std::uint32_t height{720};
    bool resizable{true};
    bool highDpi{true};
    bool vulkan{true};
};

class Window final {
public:
    Window() noexcept = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&& other) noexcept;
    Window& operator=(Window&& other) noexcept;

    [[nodiscard]] static WindowResult Create(
        const WindowCreateInfo& createInfo,
        Window& window) noexcept;

    void Close() noexcept;
    void PollEvents() noexcept;
    void RequestClose() noexcept;

    [[nodiscard]] bool IsOpen() const noexcept;
    [[nodiscard]] bool ShouldClose() const noexcept;
    [[nodiscard]] std::uint32_t GetWidth() const noexcept;
    [[nodiscard]] std::uint32_t GetHeight() const noexcept;

    // Opaque platform handle. Do not cast it in application code.
    // KryonGL will consume this handle when surface creation is added.
    [[nodiscard]] void* GetNativeHandle() const noexcept;

private:
    struct Impl;
    explicit Window(std::unique_ptr<Impl> implementation) noexcept;
    std::unique_ptr<Impl> implementation_;
};

[[nodiscard]] const char* ToString(WindowResult result) noexcept;

} // namespace kryon
