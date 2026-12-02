# Kryon Engine

Kryon Engine is a C++20 engine built on the KryonGL graphics API in this same repository.

## 0.1.2 — Vulkan presentation surface foundation

- Creates and owns a KryonGL graphics instance.
- Selects the graphics backend through an engine configuration.
- Reports the backend and detected graphics devices.
- Provides separate 2D and 3D render-command queues.
- Adds an SDL2 window platform layer.
- Connects an SDL2 Vulkan-capable window to KryonGL.
- Enables the SDL-required Vulkan instance extensions and creates a Vulkan presentation surface.
- Destroys the surface before destroying the Vulkan instance.
- Exposes whether a presentation surface was created successfully.

## Important rendering status

This milestone creates a Vulkan instance and, when a native SDL2 window is supplied, a Vulkan presentation surface. It does **not** create a swapchain or present frames yet. There is no GPU drawing, graphics pipeline, shader execution or texture upload yet.

The 2D and 3D renderers remain CPU-side command queues. Texture IDs, mesh IDs and material IDs are reserved handles for the future resource system.

## Window and graphics initialization

Create the window first, then pass its native handle into the engine configuration. Keep the window alive until after Engine::Shutdown().

~~~cpp
#include <kryon/engine.hpp>
#include <kryon/platform/window.hpp>

kryon::Window window;
kryon::WindowCreateInfo windowInfo{};
windowInfo.title = "My Kryon Game";

if (kryon::Window::Create(windowInfo, window) != kryon::WindowResult::Success) {
    return 1;
}

kryon::Engine engine;
kryon::EngineConfig config{};
config.applicationName = "My Kryon Game";
config.graphicsBackend = kryongl::Backend::Vulkan;
config.nativeWindowHandle = window.GetNativeHandle();

if (engine.Initialize(config) != kryongl::Result::Success) {
    return 1;
}

if (engine.HasPresentationSurface()) {
    // Vulkan surface is ready; swapchain creation is the next graphics milestone.
}

engine.Shutdown();
window.Close();
~~~

SDL2 is optional and disabled by default. Enable it with -DKRYON_ENGINE_ENABLE_SDL2=ON; CMake then requires SDL2 development files. Without SDL2, the platform-window API returns WindowResult::PlatformUnavailable, and Vulkan initialization is headless only.

SDL2 supports desktop systems and Android, but Android-specific lifecycle, touch input and device testing still need implementation.

## Repository relationship

The ../kryongl directory is added as a CMake subdirectory. There is no copied renderer and no separate KryonGL dependency checkout.

## Build on Ubuntu

Install the compiler, CMake, Vulkan and SDL2 development packages:

~~~bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libvulkan-dev mesa-vulkan-drivers libsdl2-dev
~~~

Configure and build:

~~~bash
cmake -S kryon-engine -B build -DKRYON_ENGINE_ENABLE_VULKAN=ON -DKRYON_ENGINE_ENABLE_SDL2=ON
cmake --build build --parallel
~~~

For headless core development:

~~~bash
cmake -S kryon-engine -B build-null -DKRYON_ENGINE_ENABLE_VULKAN=OFF -DKRYON_ENGINE_ENABLE_SDL2=OFF
cmake --build build-null --parallel
~~~

## Planned engine modules

- Vulkan physical-device selection and present queue
- Swapchain and frame presentation
- Graphics pipeline and shader execution
- Resource loading for textures, meshes and materials
- 2D and 3D cameras
- Scene and node system
- Input mapping, including touch controls
- Physics and animation
- KRY language integration (syntax will be defined by the project creator)
- Editor integration with Kessel Studio Code

The current version is an initialization, window and Vulkan-surface foundation, not yet a complete real-time renderer or editor.
