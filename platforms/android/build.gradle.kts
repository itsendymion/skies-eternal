// The Android app wraps the game library that the android-arm64 CMake presets build.
// Build the preset first; see README.md in this directory.
plugins {
    id("com.android.application") version "8.7.3" apply false
}
