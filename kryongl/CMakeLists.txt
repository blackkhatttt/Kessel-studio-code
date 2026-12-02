cmake_minimum_required(VERSION 3.20)
project(KryonGL VERSION 0.1.0 LANGUAGES CXX)

option(KRYONGL_BUILD_TESTS "Build KryonGL tests" ON)
option(KRYONGL_ENABLE_VULKAN "Build the Vulkan backend" OFF)
option(KRYONGL_ENABLE_SDL2 "Enable SDL2 window surface integration" OFF)
option(KRYONGL_BUILD_TEST_APP "Build the Vulkan test application" ON)

add_library(kryongl
    src/core/instance.cpp
    src/backends/null/null_backend.cpp
)
add_library(KryonGL::KryonGL ALIAS kryongl)

target_compile_features(kryongl PUBLIC cxx_std_20)
target_include_directories(kryongl
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(KRYONGL_ENABLE_VULKAN)
    find_package(Vulkan REQUIRED)
    target_sources(kryongl PRIVATE src/backends/vulkan/vulkan_backend.cpp)
    target_link_libraries(kryongl PRIVATE Vulkan::Vulkan)
    target_compile_definitions(kryongl PRIVATE KRYONGL_HAS_VULKAN=1)

    if(KRYONGL_BUILD_TEST_APP)
        add_executable(kryongl_test_app apps/test_app/main.cpp)
        target_link_libraries(kryongl_test_app PRIVATE KryonGL::KryonGL)
    endif()
endif()

if(KRYONGL_ENABLE_SDL2)
    if(NOT KRYONGL_ENABLE_VULKAN)
        message(FATAL_ERROR "KRYONGL_ENABLE_SDL2 requires KRYONGL_ENABLE_VULKAN")
    endif()

    find_package(SDL2 CONFIG QUIET)
    if(TARGET SDL2::SDL2)
        target_link_libraries(kryongl PRIVATE SDL2::SDL2)
    else()
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
        target_link_libraries(kryongl PRIVATE PkgConfig::SDL2)
    endif()
    target_compile_definitions(kryongl PRIVATE KRYONGL_HAS_SDL2=1)
endif()

if(MSVC)
    target_compile_options(kryongl PRIVATE /W4 /permissive-)
else()
    target_compile_options(kryongl PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(KRYONGL_BUILD_TESTS)
    enable_testing()
    add_executable(kryongl_tests tests/core_tests.cpp)
    target_link_libraries(kryongl_tests PRIVATE KryonGL::KryonGL)
    add_test(NAME kryongl_core COMMAND kryongl_tests)
    if(KRYONGL_ENABLE_VULKAN AND KRYONGL_BUILD_TEST_APP)
        add_test(NAME kryongl_vulkan_smoke COMMAND kryongl_test_app)
    endif()
endif()
