#pragma once
#include <cstdint>
#include <string_view>
#include <kryongl/kryongl.hpp>
#include <kryon/renderer/renderer.hpp>
namespace kryon {
inline constexpr std::uint32_t VersionMajor = 0;
inline constexpr std::uint32_t VersionMinor = 1;
inline constexpr std::uint32_t VersionPatch = 0;
struct EngineConfig {
    std::string_view applicationName{"Kryon Engine Application"};
    std::uint32_t applicationVersion{1};
    kryongl::Backend graphicsBackend{kryongl::Backend::Vulkan};
    // The Window must remain alive until Engine::Shutdown().
    void* nativeWindowHandle{nullptr};
};
class Engine final {
public:
    Engine() noexcept = default;
    ~Engine() = default;
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    Engine(Engine&&) noexcept = default;
    Engine& operator=(Engine&&) noexcept = default;
    [[nodiscard]] kryongl::Result Initialize(const EngineConfig& config) noexcept;
    void Shutdown() noexcept;
    [[nodiscard]] bool IsInitialized() const noexcept;
    [[nodiscard]] kryongl::Backend GetGraphicsBackend() const noexcept;
    [[nodiscard]] std::uint32_t GetGraphicsDeviceCount() const noexcept;
    [[nodiscard]] const char* GetGraphicsDeviceName(std::uint32_t index) const noexcept;
    [[nodiscard]] bool HasPresentationSurface() const noexcept;
    [[nodiscard]] bool HasSwapchain() const noexcept;
    [[nodiscard]] std::uint32_t GetSwapchainImageCount() const noexcept;
    [[nodiscard]] Renderer2D& GetRenderer2D() noexcept;
    [[nodiscard]] const Renderer2D& GetRenderer2D() const noexcept;
    [[nodiscard]] Renderer3D& GetRenderer3D() noexcept;
    [[nodiscard]] const Renderer3D& GetRenderer3D() const noexcept;
    [[nodiscard]] RenderFrameStats GetPendingFrameStats() const noexcept;
    void ClearRenderCommands() noexcept;
private:
    kryongl::Instance graphicsInstance_;
    Renderer2D renderer2D_;
    Renderer3D renderer3D_;
};
[[nodiscard]] const char* GetVersionString() noexcept;
} // namespace kryon
