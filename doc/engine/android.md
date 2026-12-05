# Android

Building, installing and debugging the android apks (phone and xr). Release builds and signing are in
[devops.md](devops.md), the vulkan backend in [../tech/vulkan.md](../tech/vulkan.md).

## Setup
- `bash bsh/android/prepare.sh` downloads the sdk, ndk and gradle into `and/` (cached), needs jdk 17
- `--signed` makes a key once in `~/.config/zox_keys` (bsh/android/keys.sh), back it up

## Building
`bash bsh/android/build.sh <game> [flags]`, the apk goes in `zip/`.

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
| `--tests` | include the C test harness; `debug.zoxel.tst` selects a test through adb |
| `--mixer` | build with SDL_mixer |

Common runs:
```bash
bash bsh/android/build.sh zoxel --debug --install --logs            # debug on a phone
bash bsh/android/build.sh zoxel --release --signed --install        # release on a phone
bash bsh/android/build.sh zoxel --release --signed --xr --install   # release on a headset
bash bsh/android/build.sh zoxel --vulkan --debug --logs --install   # vulkan, android 7 (api 24) up
```

The app id is `org.<game>`, with `.xr` and `.debug` added for those builds, so they install side by side.

## Smoke tests

`render_smoke` is the shared minimal material check (`src/geometry/tst/render_smoke.c`): one red geometry cube, no
realm or terrain, its mesh uploaded and drawn by a camera. It fails if the centre screenshot has no red cube pixels.
`terrain_smoke` adds the separate chunk-mesh antithesis: one textured block in the small chunk fixture, with real mesh
publication and non-background centre pixels required. The adb runner also minimizes with Home, relaunches, and checks
focus-loss/restore events, the same process id, and crash and graphics errors. `gpu_restore_android` does this in a live
game with terrain and UI visible, and checks the real dispose/restore hooks, GPU resource counts and before/after views.
Initialization systems record entities whose GPU creation was skipped while disposed, and the normal disposed lists restore
exactly those entities. Do not infer this from `MeshDirty` or `BuildMesh`: doing so allocated 24 unwanted colour buffers
for invisible block models. `gpu_restore_pending` covers an initialization interrupted by disposal and an entity spawned
afterward (six checks); `gpu_restore_game` requires exact native resource counts before and after restoration.
On 2026-12-06 the x86_64 Vulkan emulator using the host Radeon 780M passed `render_smoke` (8,000 red cube pixels),
`terrain_smoke` (24,306 drawn pixels), menu Home/relaunch in the same process, and all 24 `gpu_restore_android` checks
after a real Home/relaunch during terrain loading. Physical-phone verification remains a separate check.
Logs and captures go to `tst/android/`.
When a native test saves a PPM, the runner copies it from the app to `<test>.ppm` there; this works even after the test
has closed its window.

```bash
# a phone or Waydroid, arm64:
bash bsh/android/build.sh zoxel --debug --tests --opengl
bash bsh/android/tst.sh zip/zoxel_android_arm_<date>.apk

# an x86_64 emulator, as GitHub's android_test job uses:
zox_android_abi=x86_64 bash bsh/android/build.sh zoxel --debug --tests --opengl
bash bsh/android/emulator_tst.sh zip/zoxel_android_x64_<date>.apk
# on a supported host, real gpu + adb captures instead of swiftshader:
zox_android_abi=x86_64 bash bsh/android/build.sh zoxel --debug --tests --vulkan
zox_android_gpu=host zox_android_tests=perf_terrain bash bsh/android/emulator_tst.sh zip/zoxel_android_x64_vulkan_<date>.apk
```

Use `--no-install` with an installed test APK, `--render-only` for just the native checks, `--lifecycle-only` for
menu Home/restore, or `--restore-only` for the in-game GPU lifecycle test. `zox_android_tests="render_smoke terrain_smoke"` overrides the native set,
`zox_android_vk_workers=0` records Vulkan draws on the main thread for a synchronization comparison;
`zox_android_vk_direct=1` replaces indirect draws with direct ones in test builds; `zox_android_vk_nocull=1`
disables culling, and `zox_android_cpu_meshing=1` selects CPU meshing as a control. Smoke fixtures set their own
`--noskybox --nopost`; the runner does not disable effects for other tests. `zox_android_tst_dir` changes the output folder and `zox_android_package` overrides the app id. Any adb device works;
Waydroid must appear in `adb devices`. CI runs an x86_64 Android emulator, and the Android release builds wait for it.

## Local Waydroid testing

`bash bsh/android/waydroid_prepare.sh` installs and initializes Waydroid and its Android container, then exits. Initialization
invokes sudo, so you can enter your password when prompted. `bash bsh/android/waydroid_run.sh` starts the prepared session and
returns; it does not wait for adb. If the container is frozen, the run script invokes `sudo waydroid container unfreeze`
before starting it. adb installation and log capture remain separate steps.

```bash
bash bsh/android/waydroid_prepare.sh
```

Then use `bash bsh/android/build.sh zoxel --release --vulkan` to build, `bash bsh/android/install.sh` to install the newest
APK, and `bash bsh/android/run.sh` to launch and follow logs. Waydroid must expose a usable Android Vulkan driver;
software GLES is not verification of the affected Vulkan path. Check the actual capture before treating a run as proof.

For a phone-side UV diagnostic without changing normal builds, use `zox_extra_dflags=-Dzox_gpu_uv_debug` with the
Vulkan Android build. Opaque GPU terrain then shows raw UVs as red/green instead of its texture, lighting and fog. This
is a diagnostic view, not a fix; transfer the local APK with LocalSend or install it through adb.

## Installing and logs
- `bash bsh/android/install.sh [game]` installs the newest `zip/<game>_android_arm*.apk`
- `bash bsh/android/run.sh` starts the app and follows its log (SDL, OpenXR, Zoxel, crashes)

By hand with adb:
```bash
adb install -r zip/zoxel_android_arm_<date>.apk
adb shell pidof -s org.zoxel                          # the process id
adb logcat --pid="$(adb shell pidof -s org.zoxel | tr -d '\r')" -v threadtime "Zoxel:I" "SDL:I" "*:S"
adb logcat -c                                         # clear old lines
```
