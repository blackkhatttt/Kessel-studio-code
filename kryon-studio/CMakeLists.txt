cmake_minimum_required(VERSION 3.20)
project(KryonStudio VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

set(KRYON_STUDIO_COMMON_SOURCES
    src/scene_document.cpp
    src/scene_document.hpp
    src/viewport_widget.cpp
    src/viewport_widget.hpp
)

if(ANDROID)
    qt_add_executable(kryon_studio_mobile MANUAL_FINALIZATION
        src/mobile_main.cpp
        src/mobile_editor_widget.cpp
        src/mobile_editor_widget.hpp
        ${KRYON_STUDIO_COMMON_SOURCES}
    )
    target_link_libraries(kryon_studio_mobile PRIVATE Qt6::Widgets)
    target_include_directories(kryon_studio_mobile PRIVATE src)
    set_target_properties(kryon_studio_mobile PROPERTIES
        QT_ANDROID_PACKAGE_NAME "com.kryon.studio"
        QT_ANDROID_APP_NAME "Kryon Studio"
    )
    qt_finalize_executable(kryon_studio_mobile)
else()
    add_executable(kryon_studio
        src/main.cpp
        src/editor_window.cpp
        src/editor_window.hpp
        ${KRYON_STUDIO_COMMON_SOURCES}
    )
    target_link_libraries(kryon_studio PRIVATE Qt6::Widgets)
    target_include_directories(kryon_studio PRIVATE src)
endif()

if(MSVC)
    if(TARGET kryon_studio)
        target_compile_options(kryon_studio PRIVATE /W4 /permissive-)
    endif()
    if(TARGET kryon_studio_mobile)
        target_compile_options(kryon_studio_mobile PRIVATE /W4 /permissive-)
    endif()
else()
    if(TARGET kryon_studio)
        target_compile_options(kryon_studio PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    if(TARGET kryon_studio_mobile)
        target_compile_options(kryon_studio_mobile PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()
