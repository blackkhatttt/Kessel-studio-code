#pragma once

#include <cstdint>
#include <memory>

#include <kryongl/kryongl.hpp>

namespace kryongl::detail {

class BackendContext {
public:
    virtual ~BackendContext() = default;
    [[nodiscard]] virtual Backend GetType() const noexcept = 0;
    [[nodiscard]] virtual std::uint32_t GetPhysicalDeviceCount() const noexcept = 0;
    [[nodiscard]] virtual const char* GetPhysicalDeviceName(std::uint32_t index) const noexcept = 0;
    [[nodiscard]] virtual bool HasPresentationSurface() const noexcept = 0;
    [[nodiscard]] virtual bool HasSwapchain() const noexcept = 0;
    [[nodiscard]] virtual std::uint32_t GetSwapchainImageCount() const noexcept = 0;
};

[[nodiscard]] std::unique_ptr<BackendContext> CreateNullBackend() noexcept;

#if defined(KRYONGL_HAS_VULKAN)
[[nodiscard]] std::unique_ptr<BackendContext> CreateVulkanBackend(
    const ApplicationInfo& application,
    void* nativeWindowHandle) noexcept;
#endif

} // namespace kryongl::detail
