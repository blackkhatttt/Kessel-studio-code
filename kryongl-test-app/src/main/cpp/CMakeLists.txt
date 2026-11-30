cmake_minimum_required(VERSION 3.22.1)
project(KryonGLAndroidTest LANGUAGES CXX)

add_library(kryongl_android SHARED
    native_bridge.cpp
    android_vulkan_renderer.cpp
    ../../../../kryongl/src/core/instance.cpp
    ../../../../kryongl/src/backends/null/null_backend.cpp
    ../../../../kryongl/src/backends/vulkan/vulkan_backend.cpp
)

target_compile_features(kryongl_android PRIVATE cxx_std_20)
target_compile_definitions(kryongl_android PRIVATE KRYONGL_HAS_VULKAN=1)
target_include_directories(kryongl_android PRIVATE
    ../../../../kryongl/include
    ../../../../kryongl/src
)

find_library(vulkan-lib vulkan REQUIRED)
find_library(log-lib log REQUIRED)
find_library(android-lib android REQUIRED)

target_link_libraries(kryongl_android PRIVATE ${vulkan-lib} ${log-lib} ${android-lib})
