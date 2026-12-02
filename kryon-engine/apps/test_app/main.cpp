#include <kryon/engine.hpp>

#include <iostream>

int main() {
    std::cout << "Kryon Engine " << kryon::GetVersionString() << '\n';
    std::cout << "Initializing graphics through KryonGL...\n";

    kryon::Engine engine;
    kryon::EngineConfig config{};
#ifdef KRYON_ENGINE_TEST_NULL_BACKEND
    config.graphicsBackend = kryongl::Backend::Null;
#endif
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

    const kryon::SpriteCommand sprite{
        .textureId = 1,
        .position = {100.0F, 100.0F},
        .size = {64.0F, 64.0F}
    };
    const kryon::MeshCommand mesh{
        .meshId = 1,
        .materialId = 1
    };

    if (!engine.GetRenderer2D().SubmitSprite(sprite) ||
        !engine.GetRenderer3D().SubmitMesh(mesh)) {
        std::cerr << "Failed to queue renderer commands.\n";
        return 2;
    }

    const kryon::RenderFrameStats stats = engine.GetPendingFrameStats();
    std::cout << "Queued 2D sprite commands: " << stats.spriteCommands << '\n';
    std::cout << "Queued 3D mesh commands: " << stats.meshCommands << '\n';
    std::cout << "Note: commands are queued only; KryonGL does not draw frames yet.\n";

    engine.Shutdown();
    std::cout << "Kryon Engine shutdown complete.\n";
    return 0;
}
