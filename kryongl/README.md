# KryonGL
KryonGL is an independent, cross-platform graphics API written in C++20. Applications use the KryonGL public API; graphics APIs such as Vulkan remain implementation details.

## Current status — 0.1.1 development
- Public C++20 API and backend abstraction.
- Null backend for deterministic core tests.
- Initial Vulkan backend creates a Vulkan instance and enumerates physical devices.
- KryonGL Test App is a console smoke-test application using only the public KryonGL API.
- GitHub Actions builds against Mesa's software Vulkan driver and runs the smoke test.

This is the first Vulkan initialization milestone, not a renderer yet. It does not create a window, swapchain, graphics pipeline, or draw frames.

## Build and run
Requirements: CMake 3.20+, a C++20 compiler, Vulkan headers/loader and a Vulkan driver.

~~~sh
cmake -S . -B build -DKRYONGL_ENABLE_VULKAN=ON -DKRYONGL_BUILD_TESTS=ON -DKRYONGL_BUILD_TEST_APP=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/kryongl_test_app
~~~

On Ubuntu, install dependencies with:

~~~sh
sudo apt-get update
sudo apt-get install -y build-essential cmake libvulkan-dev mesa-vulkan-drivers vulkan-tools
~~~

## Test app
The test app initializes Vulkan through kryonGL::CreateInstance and prints the detected physical devices. It demonstrates how an external application can consume KryonGL without calling Vulkan directly.

## Layout
- include/kryongl/: public API
- src/core/: API implementation and backend contracts
- src/backends/: backend implementations
- apps/test_app/: manual integration test application
- tests/: automated tests
