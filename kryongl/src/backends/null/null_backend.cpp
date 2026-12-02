#include "../../core/backend.hpp"

namespace kryongl::detail {
namespace {

class NullBackend final : public BackendContext {
public:
    [[nodiscard]] Backend GetType() const noexcept override { return Backend::Null; }
    [[nodiscard]] std::uint32_t GetPhysicalDeviceCount() const noexcept override { return 0; }
    [[nodiscard]] const char* GetPhysicalDeviceName(std::uint32_t) const noexcept override { return ""; }
    [[nodiscard]] bool HasPresentationSurface() const noexcept override { return false; }
    [[nodiscard]] bool HasSwapchain() const noexcept override { return false; }
    [[nodiscard]] std::uint32_t GetSwapchainImageCount() const noexcept override { return 0; }
};

} // namespace

std::unique_ptr<BackendContext> CreateNullBackend() noexcept {
    try {
        return std::make_unique<NullBackend>();
    } catch (...) {
        return {};
    }
}

} // namespace kryongl::detail
