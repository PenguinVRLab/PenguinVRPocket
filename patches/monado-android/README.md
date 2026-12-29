# Monado patches for the phone's OpenXR runtime

PenguinVRPocket runs on a phone through Monado's Android runtime (the in-process build,
`org.freedesktop.monado.openxr_runtime.in_process`). These patches apply to upstream Monado at commit
`09741cbc`. They are for the phone's runtime only, not for the Monado inside the WiVRn server.

Apply from the root of the Monado checkout:

```
git apply /path/to/PenguinVRPocket/patches/monado-android/0001-android-accel-gravity-correction.patch
cp -r /path/to/PenguinVRPocket/patches/monado-android/files/. .
git apply /path/to/PenguinVRPocket/patches/monado-android/0002-android-snap-tilt-to-gravity.patch
git apply /path/to/PenguinVRPocket/patches/monado-android/0003-mesh-show-nothing-outside-the-sub-image.patch
git apply /path/to/PenguinVRPocket/patches/monado-android/0004-android-system-ui-no-window-no-crash.patch
```

`files/` holds new source files at their path in the Monado tree. Patch 0002 holds only the hooks into
`android_sensors.c` and `.h`, and applies on top of 0001.

Build the runtime with Monado's own Gradle build:

```
./gradlew :src:xrt:targets:openxr_android:assembleInProcessDebug
```

| patch | what it does |
|---|---|
| 0001 | Feeds the accelerometer to the 3DOF fusion, in the gyroscope's frame, so pitch and roll no longer drift. |
| 0002 and `files/` | Sets the tilt from gravity in one step when tracking starts, and when sensor events come back after a gap. |
| 0003 | The lens mesh shows nothing outside the rectangle the app submitted. |
| 0004 | The step that hides Android's system bars returns when its view has no window, so the app survives a press of the power button. |
