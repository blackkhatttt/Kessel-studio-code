cmake_minimum_required(VERSION 3.20)
project(KryonStudio VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)
add_executable(kryon_studio
    src/main.cpp
    src/editor_window.cpp
    src/editor_window.hpp
    src/viewport_widget.cpp
    src/viewport_widget.hpp
)
target_link_libraries(kryon_studio PRIVATE Qt6::Widgets)
target_include_directories(kryon_studio PRIVATE src)
if(MSVC)
    target_compile_options(kryon_studio PRIVATE /W4 /permissive-)
else()
    target_compile_options(kryon_studio PRIVATE -Wall -Wextra -Wpedantic)
endif()
