# Console-driven terrain playtest

`terrain_playtest` runs the real game with a normal player spawn, releases its camera into free-roam, circles the nearby
terrain, then moves below it. It is a scripted local test, not a network or production remote-control interface.

Run it through the game-test runner:

```sh
bash bsh/game_tests/run.sh terrain_playtest --vulkan --gpu --visible
```

- `--vulkan` / `--opengl`: choose the rendering backend.
- `--gpu`: use the real GPU instead of software rendering.
- `--visible`: show the game while the camera is driven.
- `--gpu_meshing` / `--cpu_meshing`: choose the chunk mesher.
- `--release`: use the optimized test build.

The test writes and checks three captures:

```text
tst/terrain_playtest/surface.ppm
tst/terrain_playtest/roaming.ppm
tst/terrain_playtest/underside.ppm
```

The runner also leaves converted PNG images beside them. Inspect all three; a successful exit only proves the files were
written. The underside view is specifically for exposed internal faces that a normal surface view cannot show.

## Exact debug binary

To run the same unoptimized profiler binary used by `make rund`:

```sh
make bin/zoxel-dev.bin
zox_tst_dir="$PWD/tst" ./bin/zoxel-dev.bin --tst terrain_playtest --autostart --nosaves --gpu_meshing
```

The build script currently selects Vulkan by default. Use `--opengl` when building if you need the OpenGL comparison.
The test uses the normal no-save test path; do not point it at a real save unless you intend to test that save's exact
player position.

The implementation is `src/terrains/voxel/tst/terrain_playtest.c`. Change its path or timings there when a regression
needs a new angle; keeping it as a named test makes that scenario repeatable without adding gameplay debug commands.
