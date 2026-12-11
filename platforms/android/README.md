# Android app

A Gradle project that packages the game library into an APK. It wraps SDL's Java
activity and aurora's surface class, both taken from the CMake build so they match
the native code.

```sh
cmake --preset android-arm64-debug          # needs ANDROID_NDK_HOME and Rust's aarch64-linux-android target
cmake --build --preset android-arm64-debug
gradle -p platforms/android assembleDebug -PskiesNativeBuildDir=$PWD/build/android-arm64-debug
adb install platforms/android/app/build/outputs/apk/debug/app-debug.apk
```

Gradle 8.12 and JDK 17 are what CI uses. The app opens the launcher, where the disc (and,
optionally, font_western.bin) are chosen with Android's file picker (or found in the app's folder on
shared storage); see [docs/android.md](../../docs/android.md) for both ways and how to play.
