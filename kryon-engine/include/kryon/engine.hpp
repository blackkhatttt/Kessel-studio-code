#pragma once

#include <cstdint>
#include <string_view>

#include <kryongl/kryongl.hpp>

namespace kryon {

inline constexpr std::uint32_t VersionMajor = 0;
inline constexpr std::uint32_t VersionMinor = 1;
inline constexpr std::uint32_t VersionPatch = 0;

struct EngineConfig {
    std::string_view applicationName{"Kryon Engine Application"};
    std::uint32_t applicationVersion{1};
    kryongl::Backend graphicsBackend{kryongl::Backend::Vulkan};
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

private:
    kryongl::Instance graphicsInstance_;
};

[[nodiscard]] const char* GetVersionString() noexcept;

} // namespace kryon
