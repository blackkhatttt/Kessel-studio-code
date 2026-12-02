#include <kryon/engine.hpp>
#include <utility>
namespace kryon {
kryongl::Result Engine::Initialize(const EngineConfig& config) noexcept {
    if (config.applicationName.empty()) return kryongl::Result::InvalidArgument;
    kryongl::InstanceCreateInfo createInfo{};
    createInfo.application.name = config.applicationName;
    createInfo.application.version = config.applicationVersion;
    createInfo.backend = config.graphicsBackend;
    createInfo.nativeWindowHandle = config.nativeWindowHandle;
    kryongl::Instance newGraphicsInstance;
    const kryongl::Result result = kryongl::CreateInstance(createInfo, newGraphicsInstance);
    if (result != kryongl::Result::Success) return result;
    graphicsInstance_ = std::move(newGraphicsInstance);
    return kryongl::Result::Success;
}
void Engine::Shutdown() noexcept {
    ClearRenderCommands();
    graphicsInstance_ = kryongl::Instance{};
}
bool Engine::IsInitialized() const noexcept { return graphicsInstance_.IsInitialized(); }
kryongl::Backend Engine::GetGraphicsBackend() const noexcept { return graphicsInstance_.GetBackend(); }
std::uint32_t Engine::GetGraphicsDeviceCount() const noexcept { return graphicsInstance_.GetPhysicalDeviceCount(); }
const char* Engine::GetGraphicsDeviceName(std::uint32_t index) const noexcept { return graphicsInstance_.GetPhysicalDeviceName(index); }
bool Engine::HasPresentationSurface() const noexcept { return graphicsInstance_.HasPresentationSurface(); }
bool Engine::HasSwapchain() const noexcept { return graphicsInstance_.HasSwapchain(); }
std::uint32_t Engine::GetSwapchainImageCount() const noexcept { return graphicsInstance_.GetSwapchainImageCount(); }
Renderer2D& Engine::GetRenderer2D() noexcept { return renderer2D_; }
const Renderer2D& Engine::GetRenderer2D() const noexcept { return renderer2D_; }
Renderer3D& Engine::GetRenderer3D() noexcept { return renderer3D_; }
const Renderer3D& Engine::GetRenderer3D() const noexcept { return renderer3D_; }
RenderFrameStats Engine::GetPendingFrameStats() const noexcept {
    return {renderer2D_.GetCommandCount(), renderer3D_.GetCommandCount()};
}
void Engine::ClearRenderCommands() noexcept {
    renderer2D_.Clear();
    renderer3D_.Clear();
}
const char* GetVersionString() noexcept { return "0.1.0"; }
} // namespace kryon
