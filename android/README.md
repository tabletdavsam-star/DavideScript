# DavideScript Android 3.0

This Android Studio project compiles the **same C++17 lexer, parser, environment, built-ins and runtime** used by the desktop CLI. It does not implement a second DavideScript interpreter or a replacement language.

## Build
1. Open this `android/` directory in Android Studio.
2. Install Android SDK 35, Android NDK and CMake 3.22.1 from SDK Manager.
3. Sync Gradle and build the `app` debug variant.

## Implemented foundation
- Shared native interpreter compiled as an Android JNI library.
- Syntax parsing and execution through the original DavideScript parser/runtime.
- Basic mobile editor, single-file .ScriptD import/export and output/error console.

## Compatibility work still required
Sharing the language engine guarantees identical language semantics, not automatic availability of every desktop operating-system capability. Android sandbox storage, project-folder and plugin import/export, platform-specific APIs, desktop GUI dependencies, interactive input, execution cancellation, editor syntax coloring and full device testing must be completed before claiming every desktop project runs unchanged on Android. The Android app must not silently emulate unavailable desktop APIs.
