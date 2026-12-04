# Android

Building, installing and debugging the android apks (phone and xr). Release builds and signing are in
[devops.md](devops.md), the vulkan backend in [../tech/vulkan.md](../tech/vulkan.md).

## Setup
- `bash bsh/android_prepare.sh` downloads the sdk, ndk and gradle into `and/` (cached), needs jdk 17
- `--signed` makes a key once in `~/.config/zox_keys` (bsh/android_keys.sh), back it up

## Building
`bash bsh/android.sh <game> [flags]`, the apk goes in `zip/`.

| Flag | Does |
|---|---|
| `--debug` / `--release` | the build profile (not both) |
| `--signed` / `--unsigned` | sign the apk with your key (not both) |
| `--opengl` / `--vulkan` / `--headless` | the graphics backend (opengl es by default) |
| `--xr` | an OpenXR headset build (`org.<game>.xr`) |
| `--install` | install it on the connected device |
| `--run` | start it after installing |
| `--logcat` / `--logs` | show the device's log after starting |
| `--verbose` | more build output |
| `--mixer` | build with SDL_mixer |

Common runs:
```bash
bash bsh/android.sh zoxel --debug --install --logs            # debug on a phone
bash bsh/android.sh zoxel --release --signed --install        # release on a phone
bash bsh/android.sh zoxel --release --signed --xr --install   # release on a headset
bash bsh/android.sh zoxel --vulkan --debug --logs --install   # vulkan, android 7 (api 24) up
```

The app id is `org.<game>`, with `.xr` and `.debug` added for those builds, so they install side by side.

## Local Waydroid testing

`bash bsh/waydroid_prepare.sh` installs and initializes Waydroid and its Android container, then exits. Initialization
invokes sudo, so you can enter your password when prompted. `bash bsh/waydroid_run.sh` starts the prepared session and
returns; it does not wait for adb. If the container is frozen, the run script invokes `sudo waydroid container unfreeze`
before starting it. adb installation and log capture remain separate steps.

```bash
bash bsh/waydroid_prepare.sh
```

Then use `bash bsh/android.sh zoxel --release --vulkan` to build, `bash bsh/android_install.sh` to install the newest
APK, and `bash bsh/android_rund.sh` to launch and follow logs. Waydroid must expose a usable Android Vulkan driver;
software GLES is not verification of the affected Vulkan path. Check the actual capture before treating a run as proof.

## Installing and logs
- `bash bsh/android_install.sh [game]` installs the newest `zip/<game>_android_arm*.apk`
- `bash bsh/android_rund.sh` starts the app and follows its log (SDL, OpenXR, Zoxel, crashes)

By hand with adb:
```bash
adb install -r zip/zoxel_android_arm_<date>.apk
adb shell pidof -s org.zoxel                          # the process id
adb logcat --pid="$(adb shell pidof -s org.zoxel | tr -d '\r')" -v threadtime "Zoxel:I" "SDL:I" "*:S"
adb logcat -c                                         # clear old lines
```
