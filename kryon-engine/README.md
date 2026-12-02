# Kryon Engine

Kryon Engine is a C++20 engine built on the KryonGL graphics API in this same repository.

## 0.1.1 — Window platform foundation

- Creates and owns a KryonGL graphics instance.
- Selects the graphics backend through an engine configuration.
- Reports the backend and detected graphics devices.
- Provides separate 2D and 3D render-command queues.
- Adds a platform-window API backed by SDL2 when enabled.
- Supports window sizing, resize events, close events, high-DPI and Vulkan-capable window creation.
- Includes an integration smoke-test application.

## Initial 2D and 3D API

Include `<kryon/engine.hpp>` and initialize an engine. The 2D renderer accepts sprite commands; the 3D renderer accepts mesh commands. Both queues can be inspected and cleared independently or together through the engine.

These are CPU-side command queues, not GPU rendering yet. Texture IDs, mesh IDs and material IDs are handles reserved for the future resource system. There is currently no Vulkan surface, swapchain, graphics pipeline, shader execution or frame presentation.

## Window API

Include `<kryon/platform/window.hpp>` and create a `kryon::Window` with `kryon::Window::Create`. Call `PollEvents()` in the application loop and check `ShouldClose()`. The native SDL window handle is exposed only as an opaque pointer for future platform integration.

SDL2 is optional and disabled by default. Enable it with `-DKRYON_ENGINE_ENABLE_SDL2=ON`; CMake then requires SDL2 development files. The window API remains available without SDL2, but creation returns `WindowResult::PlatformUnavailable`.

SDL2 was selected as the initial desktop/mobile platform layer because it supports desktop systems and Android. Android-specific lifecycle and touch handling still need implementation and testing.

## Repository relationship

`../kryongl` is added as a CMake subdirectory. There is no copied renderer and no separate KryonGL dependency checkout.

## Build on Ubuntu

Install the compiler, CMake and Vulkan development packages:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libvulkan-dev mesa-vulkan-drivers
```

For the SDL2 window platform, also install `libsdl2-dev`.

Configure and build:

```bash
cd kryon-engine
cmake -S . -B build -DKRYON_ENGINE_ENABLE_VULKAN=ON -DKRYON_ENGINE_ENABLE_SDL2=ON
cmake --build build --parallel
./build/kryon_engine_test_app
```

To compile without Vulkan:

```bash
cmake -S . -B build-null -DKRYON_ENGINE_ENABLE_VULKAN=OFF
cmake --build build-null --parallel
```

## Planned engine modules

- KryonGL Vulkan surface, swapchain, pipeline and frame submission
- Scene and node system
- Resource loading for textures, meshes and materials
- 2D and 3D cameras
- Input mapping, including touch controls
- Physics and animation
- KRY language integration (syntax will be defined by the project creator)
- Editor integration with Kessel Studio Code

The current version is an initialization, window and command-collection foundation, not yet a complete real-time renderer or editor.
