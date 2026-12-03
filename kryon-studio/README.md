# Kryon Studio

Kryon Studio is the editor application for Kryon Engine. The project now has a shared scene document format and separate desktop and Android frontends.

## Platforms

### Desktop

- Unreal Engine-inspired dark editor workspace.
- Central perspective viewport preview.
- Place Actors, World Outliner, Details, Content Browser and Output Log panels.
- Toolbar and menus for scene creation, saving and preview mode.
- Save scenes as `.kscene` files.

### Android

- Touch-first editor layout for phones and tablets.
- Scene viewport preview sized for smaller screens.
- Scene object list and actor creation controls.
- Save the current `.kscene` document in the application's private data directory.

Both frontends use the same `SceneDocument` model and the same versioned `.kscene` JSON format. The Android frontend is a separate layout, not a scaled desktop docking interface.

## Current limitations

The viewport is still a lightweight Qt preview and is not connected to KryonGL rendering. Play mode on desktop is a preview state, not full runtime execution. Android currently supports adding basic actor entries and saving the scene into app-private storage; importing/exporting files, editing transforms, and APK distribution are follow-up tasks.

## Desktop build

Requires CMake 3.20+, a C++20 compiler, and Qt 6 Widgets.

    cmake -S kryon-studio -B build-studio -DCMAKE_BUILD_TYPE=Release
    cmake --build build-studio --parallel
    ./build-studio/kryon_studio

## Android build

Requires Qt 6 for Android, Android SDK, and Android NDK. The GitHub Actions workflow installs these dependencies and configures the Android target:

    "$QT_ROOT_DIR/bin/qt-cmake" -S kryon-studio -B build-studio-android \
      -DCMAKE_BUILD_TYPE=Release \
      -DANDROID_SDK_ROOT="$ANDROID_HOME" \
      -DANDROID_NDK_ROOT="$ANDROID_NDK_HOME" \
      -DANDROID_ABI=arm64-v8a \
      -DANDROID_PLATFORM=android-26
    cmake --build build-studio-android --config Release --parallel

## Architecture

- `src/scene_document.*`: platform-independent scene data model and serialization.
- `src/editor_window.*`: desktop editor interface.
- `src/mobile_editor_widget.*`: Android touch interface.
- `src/viewport_widget.*`: shared lightweight viewport preview.
