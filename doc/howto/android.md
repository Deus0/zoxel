# Android

Install Zoxel on an Android phone, or build and test it yourself. Phones use the **arm64** APK. OpenXR headsets use the
Android XR build instead.

## Install and play

1. Download the Android build from [itch.io](https://deus0.itch.io/zoxel) or the
   [nightly release](https://codeberg.org/deus/zoxel/releases/tag/nightly).
2. Copy the APK to the phone and open it. Android may ask you to allow installs from the app that supplied the file.
3. Start **Zoxel** from the app launcher.

Use Vulkan on a compatible device running Android 7 or newer. Choose an OpenGL build when Vulkan is unavailable or needs
a comparison. A debug build has a different app id and can be installed beside the normal game.

An APK signed with a different key cannot replace an installed copy. Uninstalling the old copy first can remove its local
app data.

## Connect a phone with adb

On the phone, enable **Developer options**, turn on **USB debugging**, connect the USB cable and accept the phone's
authorization prompt. Then check the connection from the computer:

```bash
adb devices
```

The phone should say `device`, not `unauthorized` or `offline`. Install a downloaded or locally built APK with:

```bash
adb install -r zip/zoxel_android_arm_<date>.apk
```

Or install the newest phone APK in `zip/` and follow its logs with the project scripts:

```bash
bash bsh/android/install.sh
bash bsh/android/run.sh
```

## Build from source

The Android toolchain currently expects a Linux build computer. Start in the repository's root folder. The preparation
script needs `curl`, `unzip` and JDK 17; it downloads the Android SDK, NDK and Gradle into `and/`:

```bash
bash bsh/android/prepare.sh
```

Build a release APK:

```bash
bash bsh/android/build.sh zoxel --release --vulkan
```

The APK appears in `zip/`. To build, install and start it in one step:

```bash
bash bsh/android/build.sh zoxel --release --vulkan --install --run --logs
```

Useful variations:

```bash
bash bsh/android/build.sh zoxel --debug --opengl --install --logs
bash bsh/android/build.sh zoxel --release --vulkan --xr --install
```

- `--debug` keeps logs and uses a separate app id; `--release` makes the optimized game.
- `--vulkan` selects Vulkan; `--opengl` selects OpenGL ES.
- `--xr` makes an OpenXR headset build.
- `--install`, `--run` and `--logs` need a connected adb device.
- `--signed` signs with your own release key. See [Android engine notes](../engine/android.md) before managing keys.

## Run the Android checks

Build the test harness and run the render, terrain and minimize/restore checks on a connected phone. The last check,
`gpu_restore_android`, enters a game with terrain and UI before a real Home/relaunch cycle and compares its restored GPU
resources and view:

```bash
bash bsh/android/build.sh zoxel --debug --tests --vulkan
bash bsh/android/tst.sh zip/zoxel_android_arm_vulkan_<date>.apk
```

For a local x86_64 Android emulator instead:

```bash
zox_android_abi=x86_64 bash bsh/android/build.sh zoxel --debug --tests --vulkan
bash bsh/android/emulator_tst.sh zip/zoxel_android_x64_vulkan_<date>.apk
```

On a supported host, `zox_android_gpu=host` uses its real GPU rather than SwiftShader. Logs and captures go to
`tst/android/`; use `zox_android_tst_dir` to keep a separate output folder. Tests that save an image have it copied to
`<test>.ppm` in that folder.

Useful runner options are `--no-install`, `--render-only`, `--lifecycle-only` and `--restore-only` (the in-game GPU check). For example, repeat just the native
checks without reinstalling:

```bash
bash bsh/android/tst.sh --no-install --render-only
```

## If something goes wrong

- **No device found:** check the cable, USB debugging and the authorization prompt, then run `adb devices` again.
- **The app will not update:** check whether the old and new APKs have different signatures or app ids.
- **Vulkan fails:** try the OpenGL ES build to distinguish backend-specific trouble.
- **The screen looks wrong:** take a screenshot and save `bash bsh/android/run.sh`'s log with the report.
- **A test fails:** look in `tst/android/` for its log and any PPM capture. Keep separate runs in separate output folders.

The [Android engine notes](../engine/android.md) cover all build flags, Waydroid, test selection and the raw-UV rendering
diagnostic. [Fast tests](tests.md) explains how to turn a reproduced failure into a small automated check.
