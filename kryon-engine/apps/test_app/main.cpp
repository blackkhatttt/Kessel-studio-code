#include <kryon/engine.hpp>

#include <iostream>

int main() {
    std::cout << "Kryon Engine " << kryon::GetVersionString() << '\n';
    std::cout << "Initializing graphics through KryonGL...\n";

    kryon::Engine engine;
    const kryon::EngineConfig config{};
    const kryongl::Result result = engine.Initialize(config);

    if (result != kryongl::Result::Success) {
        std::cerr << "Engine initialization failed: "
                  << kryongl::ToString(result) << '\n';
        return 1;
    }

    std::cout << "Engine initialized successfully.\n";
    std::cout << "Graphics backend: "
              << (engine.GetGraphicsBackend() == kryongl::Backend::Vulkan
                      ? "Vulkan"
                      : "Null")
              << '\n';

    const std::uint32_t deviceCount = engine.GetGraphicsDeviceCount();
    std::cout << "Detected graphics devices: " << deviceCount << '\n';

    for (std::uint32_t index = 0; index < deviceCount; ++index) {
        std::cout << "  [" << index << "] "
                  << engine.GetGraphicsDeviceName(index) << '\n';
    }

    engine.Shutdown();
    std::cout << "Kryon Engine shutdown complete.\n';
    return 0;
}
