# KryonGL

KryonGL is an independent, cross-platform graphics API written in C++20.

The public API is designed to remain backend-independent. Applications use
KryonGL types and functions; graphics APIs such as Vulkan are implementation
details hidden behind internal backends.

## Current status

**Version:** 0.1.0 — foundation

- Public C++20 API and version constants
- Backend abstraction hidden from public headers
- Null backend for initialization and automated tests
- Vulkan backend is planned as the first real graphics backend
- CMake build and CTest integration

The Null backend is a development/testing backend, not a renderer. Vulkan
support is not implemented yet.

## Build

Requirements: CMake 3.20+ and a C++20 compiler.

```sh
cmake -S . -B build -DKRYONGL_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

When the Vulkan backend is implemented, it will be enabled with
`-DKRYONGL_ENABLE_VULKAN=ON` and requires the Vulkan SDK.

## Repository layout

- `include/kryongl/`: public API
- `src/core/`: API implementation and backend contracts
- `src/backends/`: graphics backend implementations
- `tests/`: automated core tests
