#pragma once

#include <memory>
#include <string_view>

#include <kryongl/kryongl.hpp>

namespace kryongl::detail {

class BackendContext {
public:
    virtual ~BackendContext() = default;
    [[nodiscard]] virtual Backend GetType() const noexcept = 0;
};

[[nodiscard]] std::unique_ptr<BackendContext> CreateNullBackend() noexcept;

#if defined(KRYONGL_HAS_VULKAN)
[[nodiscard]] std::unique_ptr<BackendContext> CreateVulkanBackend() noexcept;
#endif

} // namespace kryongl::detail
