cmake_minimum_required(VERSION 3.22.1)
project(KryonGLAndroidTest LANGUAGES CXX)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(GLSLANG_VALIDATOR glslangValidator REQUIRED)

set(KRYONGL_SHADER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../shaders)
set(KRYONGL_GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
set(KRYONGL_VERTEX_SPV ${KRYONGL_GENERATED_DIR}/triangle.vert.spv)
set(KRYONGL_FRAGMENT_SPV ${KRYONGL_GENERATED_DIR}/triangle.frag.spv)
set(KRYONGL_SHADER_HEADER ${KRYONGL_GENERATED_DIR}/triangle_shaders_spv.hpp)

add_custom_command(
    OUTPUT ${KRYONGL_VERTEX_SPV}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${KRYONGL_GENERATED_DIR}
    COMMAND ${GLSLANG_VALIDATOR} -V --target-env vulkan1.0
            -o ${KRYONGL_VERTEX_SPV} ${KRYONGL_SHADER_DIR}/triangle.vert
    DEPENDS ${KRYONGL_SHADER_DIR}/triangle.vert
    VERBATIM
)

add_custom_command(
    OUTPUT ${KRYONGL_FRAGMENT_SPV}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${KRYONGL_GENERATED_DIR}
    COMMAND ${GLSLANG_VALIDATOR} -V --target-env vulkan1.0
            -o ${KRYONGL_FRAGMENT_SPV} ${KRYONGL_SHADER_DIR}/triangle.frag
    DEPENDS ${KRYONGL_SHADER_DIR}/triangle.frag
    VERBATIM
)

add_custom_command(
    OUTPUT ${KRYONGL_SHADER_HEADER}
    COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/../../../tools/embed_spirv.py
            ${KRYONGL_VERTEX_SPV} ${KRYONGL_FRAGMENT_SPV}
            ${KRYONGL_SHADER_HEADER}
    DEPENDS ${KRYONGL_VERTEX_SPV} ${KRYONGL_FRAGMENT_SPV}
            ${CMAKE_CURRENT_SOURCE_DIR}/../../../tools/embed_spirv.py
    VERBATIM
)

add_custom_target(kryongl_shaders DEPENDS ${KRYONGL_SHADER_HEADER})

add_library(kryongl_android SHARED
    native_bridge.cpp
    android_vulkan_renderer.cpp
    ${KRYONGL_SHADER_HEADER}
    ../../../../kryongl/src/core/instance.cpp
    ../../../../kryongl/src/backends/null/null_backend.cpp
    ../../../../kryongl/src/backends/vulkan/vulkan_backend.cpp
)
add_dependencies(kryongl_android kryongl_shaders)

target_compile_features(kryongl_android PRIVATE cxx_std_20)
target_compile_definitions(kryongl_android PRIVATE KRYONGL_HAS_VULKAN=1)
target_include_directories(kryongl_android PRIVATE
    ${KRYONGL_GENERATED_DIR}
    ../../../../kryongl/include
    ../../../../kryongl/src
)

find_library(vulkan-lib vulkan REQUIRED)
find_library(log-lib log REQUIRED)
find_library(android-lib android REQUIRED)

target_link_libraries(kryongl_android PRIVATE ${vulkan-lib} ${log-lib} ${android-lib})
