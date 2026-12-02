cmake_minimum_required(VERSION 3.20)
project(KryonEngine VERSION 0.1.0 LANGUAGES CXX)

option(KRYON_ENGINE_ENABLE_VULKAN "Enable KryonGL Vulkan backend" ON)
option(KRYON_ENGINE_BUILD_TEST_APP "Build the Kryon Engine smoke-test app" ON)

set(KRYONGL_ENABLE_VULKAN ${KRYON_ENGINE_ENABLE_VULKAN} CACHE BOOL "Build KryonGL Vulkan backend" FORCE)
set(KRYONGL_BUILD_TESTS OFF CACHE BOOL "Build KryonGL tests" FORCE)
set(KRYONGL_BUILD_TEST_APP OFF CACHE BOOL "Build KryonGL test app" FORCE)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../kryongl
                 ${CMAKE_CURRENT_BINARY_DIR}/kryongl)

add_library(kryon_engine
    src/engine.cpp
    src/renderer/renderer_2d.cpp
    src/renderer/renderer_3d.cpp
)
add_library(Kryon::Engine ALIAS kryon_engine)

target_compile_features(kryon_engine PUBLIC cxx_std_20)
target_include_directories(kryon_engine
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(kryon_engine PUBLIC KryonGL::KryonGL)

if(MSVC)
    target_compile_options(kryon_engine PRIVATE /W4 /permissive-)
else()
    target_compile_options(kryon_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(KRYON_ENGINE_BUILD_TEST_APP)
    add_executable(kryon_engine_test_app apps/test_app/main.cpp)
    target_link_libraries(kryon_engine_test_app PRIVATE Kryon::Engine)
endif()
