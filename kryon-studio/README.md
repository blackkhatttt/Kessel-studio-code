# Kryon Studio

Kryon Studio is the desktop editor application for Kryon Engine. Its first milestone establishes the editor workspace and scene-authoring shell, with a dark layout inspired by professional real-time 3D editors.

## Editor layout

- Main menu and editor toolbar.
- Central perspective viewport preview with a grid and transform gizmo.
- Place Actors panel.
- World Outliner.
- Details panel.
- Content Browser.
- Output Log.
- Play/Stop preview state.
- New Scene and Save Scene using the .kscene scene format.

The current viewport is a UI preview and is not yet connected to KryonGL rendering. Play mode is a preview state; runtime execution and build pipeline integration will be connected in later milestones.

## Build

Requires CMake 3.20+, a C++20 compiler, and Qt 6 Widgets.

    cmake -S kryon-studio -B build-studio -DCMAKE_BUILD_TYPE=Release
    cmake --build build-studio --parallel
    ./build-studio/kryon_studio

## Initial milestone status

This milestone focuses on the desktop editor shell. The scene viewport is currently a lightweight Qt-painted preview so the interface remains usable before the Vulkan renderer is integrated. The Android application in the repository remains separate from this desktop editor.
