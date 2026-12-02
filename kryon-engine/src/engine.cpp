#include <kryon/engine.hpp>

#include <utility>

namespace kryon {

kryongl::Result Engine::Initialize(const EngineConfig& config) noexcept {
    if (config.applicationName.empty()) {
        return kryongl::Result::InvalidArgument;
    }

    kryongl::InstanceCreateInfo createInfo{};
    createInfo.application.name = config.applicationName;
    createInfo.application.version = config.applicationVersion;
    createInfo.backend = config.graphicsBackend;

    kryongl::Instance newGraphicsInstance;
    const kryongl::Result result =
        kryongl::CreateInstance(createInfo, newGraphicsInstance);

    if (result != kryongl::Result::Success) {
        return result;
    }

    graphicsInstance_ = std::move(newGraphicsInstance);
    return kryongl::Result::Success;
}

void Engine::Shutdown() noexcept {
    graphicsInstance_ = kryongl::Instance{};
}

bool Engine::IsInitialized() const noexcept {
    return graphicsInstance_.IsInitialized();
}

kryongl::Backend Engine::GetGraphicsBackend() const noexcept {
    return graphicsInstance_.GetBackend();
}

std::uint32_t Engine::GetGraphicsDeviceCount() const noexcept {
    return graphicsInstance_.GetPhysicalDeviceCount();
}

const char* Engine::GetGraphicsDeviceName(std::uint32_t index) const noexcept {
    return graphicsInstance_.GetPhysicalDeviceName(index);
}

const char* GetVersionString() noexcept {
    return "0.1.0";
}

} // namespace kryon
