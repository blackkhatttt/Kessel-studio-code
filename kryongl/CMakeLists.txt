cmake_minimum_required(VERSION 3.20)
project(KryonGL VERSION 0.1.0 LANGUAGES CXX)

option(KRYONGL_BUILD_TESTS "Build KryonGL tests" ON)
option(KRYONGL_ENABLE_VULKAN "Build the Vulkan backend" OFF)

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
endif()
