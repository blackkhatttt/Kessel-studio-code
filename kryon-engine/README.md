# Kryon Engine

Kryon Engine is a C++20 real-time engine foundation built on KryonGL. Desktop Vulkan rendering is the current development target; Android platform integration is planned.

## Current foundation

- C++20 and CMake project structure.
- KryonGL Null and Vulkan backends.
- Optional SDL2 window creation and event polling.
- Vulkan instance and SDL2 presentation surface creation.
- Physical-device selection with graphics and presentation queue support.
- Logical Vulkan device creation with VK_KHR_swapchain.
- Swapchain creation and retrieval of its images.
- CPU-side 2D sprite and 3D mesh command queues.
- CI coverage for headless Null and Vulkan + SDL2 builds.

## Build with Vulkan and SDL2

    cmake -S kryon-engine -B build -DKRYON_ENGINE_ENABLE_VULKAN=ON -DKRYON_ENGINE_ENABLE_SDL2=ON
    cmake --build build --parallel

## Headless build

    cmake -S kryon-engine -B build-null -DKRYON_ENGINE_ENABLE_VULKAN=OFF -DKRYON_ENGINE_ENABLE_SDL2=OFF
    cmake --build build-null --parallel

## Window and Vulkan initialization

Create the SDL2 window first, then pass its native handle to EngineConfig. Keep the window alive until after Engine::Shutdown().

    kryon::Window window;
    kryon::WindowCreateInfo windowInfo{};
    if (kryon::Window::Create(windowInfo, window) != kryon::WindowResult::Success) return 1;

    kryon::Engine engine;
    kryon::EngineConfig engineInfo{};
    engineInfo.graphicsBackend = kryongl::Backend::Vulkan;
    engineInfo.nativeWindowHandle = window.GetNativeHandle();
    if (engine.Initialize(engineInfo) != kryongl::Result::Success) return 1;

    const bool readyToPresent = engine.HasSwapchain();
    const std::uint32_t backBufferCount = engine.GetSwapchainImageCount();

    engine.Shutdown();
    window.Close();

## Current rendering limitations

KryonGL now creates a Vulkan swapchain and retrieves its images, but it does not yet acquire images, record command buffers, submit GPU work, or present frames. The 2D and 3D renderer APIs still queue CPU-side commands only. Render passes, pipelines, shaders, synchronization, resize-driven swapchain recreation, and actual 2D/3D drawing remain future milestones.

SDL2 Android lifecycle integration and touch input are not implemented yet.
