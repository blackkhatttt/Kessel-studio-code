# Kryon Engine

Kryon Engine is a C++20 engine built on the KryonGL graphics API in this same repository.

## 0.1.0 — Foundation

- Creates and owns a KryonGL graphics instance.
- Selects the graphics backend through an engine configuration.
- Reports the backend and detected graphics devices.
- Provides separate 2D and 3D render-command queues.
- Exposes shared vector, color and transform data types.
- Includes an integration smoke-test application.
- Does not call Vulkan directly; graphics initialization is delegated to KryonGL.

## Initial 2D and 3D API

Include `<kryon/engine.hpp>` and initialize an engine. The 2D renderer accepts sprite commands; the 3D renderer accepts mesh commands. Both queues can be inspected and cleared independently or together through the engine.

These are CPU-side command queues, not GPU rendering yet. Texture IDs, mesh IDs and material IDs are handles reserved for the future resource system. There is currently no window, swapchain, graphics pipeline, shader execution or frame presentation.

## Repository relationship

`../kryongl` is added as a CMake subdirectory. There is no copied renderer and no separate KryonGL dependency checkout.

## Build on Ubuntu

Install the compiler, CMake and Vulkan development packages:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libvulkan-dev mesa-vulkan-drivers vulkan-tools
```

Configure and build:

```bash
cd kryon-engine
cmake -S . -B build -DKRYON_ENGINE_ENABLE_VULKAN=ON
cmake --build build --parallel
./build/kryon_engine_test_app
```

To compile without Vulkan for API/core development:

```bash
cmake -S . -B build-null -DKRYON_ENGINE_ENABLE_VULKAN=OFF
cmake --build build-null --parallel
```

The default test application requests Vulkan, so the null-only build is a compile check rather than a successful Vulkan runtime test.

## Planned engine modules

- Window and platform layer
- KryonGL swapchain, pipeline and frame submission
- Scene and node system
- Resource loading for textures, meshes and materials
- 2D and 3D cameras
- Input and project settings
- Physics and animation
- KRY language integration (syntax will be defined by the project creator)
- Editor integration with Kessel Studio Code

The current version is an initialization and command-collection foundation, not yet a complete real-time renderer or editor.
