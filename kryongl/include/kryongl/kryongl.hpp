#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

namespace kryongl {

inline constexpr std::uint32_t VersionMajor = 0;
inline constexpr std::uint32_t VersionMinor = 1;
inline constexpr std::uint32_t VersionPatch = 0;

enum class Backend : std::uint8_t { Null, Vulkan };
enum class Result : std::uint8_t {
    Success,
    InvalidArgument,
    BackendUnavailable,
    InitializationFailed
};

struct ApplicationInfo {
    std::string_view name{"KryonGL Application"};
    std::uint32_t version{1};
};

struct InstanceCreateInfo {
    ApplicationInfo application{};
    Backend backend{Backend::Null};
    // Optional native window handle supplied by the platform layer.
    // When SDL2 support is enabled, Vulkan creates a surface and swapchain.
    void* nativeWindowHandle{nullptr};
};

class Instance final {
public:
    Instance() noexcept;
    ~Instance();
    Instance(const Instance&) = delete;
    Instance& operator=(const Instance&) = delete;
    Instance(Instance&& other) noexcept;
    Instance& operator=(Instance&& other) noexcept;

    [[nodiscard]] bool IsInitialized() const noexcept;
    [[nodiscard]] Backend GetBackend() const noexcept;
    [[nodiscard]] std::uint32_t GetPhysicalDeviceCount() const noexcept;
    [[nodiscard]] const char* GetPhysicalDeviceName(std::uint32_t index) const noexcept;
    [[nodiscard]] bool HasPresentationSurface() const noexcept;
    [[nodiscard]] bool HasSwapchain() const noexcept;
    [[nodiscard]] std::uint32_t GetSwapchainImageCount() const noexcept;

private:
    struct Impl;
    explicit Instance(std::unique_ptr<Impl> implementation) noexcept;
    std::unique_ptr<Impl> implementation_;
    friend Result CreateInstance(const InstanceCreateInfo&, Instance&) noexcept;
};

[[nodiscard]] Result CreateInstance(
    const InstanceCreateInfo& createInfo,
    Instance& instance) noexcept;
[[nodiscard]] const char* ToString(Result result) noexcept;

} // namespace kryongl
