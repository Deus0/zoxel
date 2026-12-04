# Metrics

Measured numbers, newest first: rendering speed per backend and how alike the backends draw. Add a section a run
(its date, commit, machine and settings) rather than editing old ones, so changes show over time.

## How to measure

- **Speed**: `perf_idle` (terrain/tst, was `render_fps`) waits for streaming to settle, then counts 8 seconds of frames
  standing still (idle rendering); `perf_stream` times chunk steps settling as the player walks (stream remeshing).
  Release builds with the tests, the real gpu, no vsync, the same seed, alternating backends:
  ```bash
  zox_extra_dflags="-Dzox_tests" bash bsh/build.sh zoxel --release --logs --out perf_gl
  zox_extra_dflags="-Dzox_tests" bash bsh/build.sh zoxel --release --logs --vulkan --out perf_vk
  cd bin/perf_vk && zox_tst_seed=666 ./perf_vk.bin --tst perf_idle --autostart --far 32 --nosaves --novsync
  ```
  Compare runs by their chunks and instances drawn too (the line's `chunks [n] instances [n]`): a different scene
  isn't a comparison. Other sessions' builds and tests on the machine slow a run, note the load.
- **Alike**: `bash bsh/compare_backends.sh` runs each screenshot test on both backends on the real gpu and prints the
  table below: `diff` is how far apart the two images are after a blur (0 same, 1 opposite, over 0.08 flagged),
  `noise` each image's fine detail (a backend much noisier than the other is flagged: the vulkan sky's bug).
- Where the time goes: `ZOX_SAMPLE=<file>`, then `bash bsh/sample_report.sh <file> <binary> 1`.

## 2026-12-04, Edge2 headless streaming baseline

Machine: Khadas Edge2 (RK3588S, 4 A76 + 4 A55, 8GB), Ubuntu 24.04, no Vulkan driver (the Mali blob has none, Mesa's
PanVK needs the mainline panthor kernel driver). The headless release build with the tests (no rendering, CPU meshing),
`perf_terrain` near 4, far 16, vertical 3, seed 666, six moves (doc/tech/experiments.md for the command):

| Run | Load | Step settle | Mean | Median | P99 | Worst | Frames over 11.1ms |
|---|---|---|---|---|---|---|---|
| control 1 | 30.3s | 10.73s | 9.03ms | 8.75ms | 21.29ms | 32.08ms | 360 of 3184 |
| control 2 | – | 10.89s | 9.20ms | 8.83ms | 23.52ms | 36.43ms | 438 of 3204 |

| skip the lod start rebuild, border heal, 1 | 30.3s | 10.13s | 8.49ms | 8.03ms | 23.51ms | 32.83ms | 211 of 3094 |
| skip the lod start rebuild, border heal, 2 | 31.3s | 10.01s | 8.56ms | 8.07ms | 24.07ms | 34.65ms | 226 of 3070 |

An average streaming frame (control): 6.47ms systems, 1.22ms merges (0.58ms of it observers), 1.34ms the rest; 152.8 commands
(122.8 adds, 16.1 removes, 9.9 sets, 3.9 deletes) over 10 merges. These are CPU numbers only: compare runs on this
machine, not with the desktop's Vulkan GPU meshing ones below.

## 2026-12-03, far-32 scaling baseline

Near 4, far 32, vertical 3, release Vulkan GPU meshing, seed 666. Initial load was 15.855s and idle averaged 2.49ms.
Streaming settled in 3.361s on average, with an 11.73ms average frame: 8.00ms systems, 3.12ms merges and 0.61ms
remaining. This is still CPU-bound during streaming despite low idle cost.

A repeat measured 1,108.6 commands per frame: 574.0 adds, 363.5 removes, 160.2 sets and 11.0 deletes, across 10 merge
calls. Most structural commands correspond to streamed entity creation and necessary build-state transitions. Future
large gains need a measured lifecycle/pooling or data-flow design while preserving event tags and idle query behavior.

## 2026-12-03, camera-phase terrain transitions

The queue, transition and hold systems now run together in `zoxp_cameras`, after transforms and before rendering. They
previously sat between multithreaded layout and IK systems, adding two pipeline sync points. `pipeline_syncs` returns
from 13 to its expected 11 and passes; `perf_terrain` reports 10 merge calls during streaming instead of 12. Typical
frames were 9.76/10.60ms at near 4/6, with transition averages 1.06/1.18ms. Merge milliseconds remain similar because
the remaining merges are busier.

Pipeline, light-flash, full flicker and all four seam combinations passed. The flicker soak reported no blanks, partial
meshes or seams. Both benchmark captures were inspected.

## 2026-12-03, initialize new chunks with open active depth

New textured chunks now start with `ActiveDepth = chunk_side_open`. Previously, the missing-component fallback walked
materials and meshes before the first reveal even though nothing was shown. Near-4 material traversal fell from about
3.13 million calls to 1.44 million, and initial load improved to 7.139s; near 6 fell to 1.58 million calls and 8.234s.
Streaming averages remain comparable and idle behavior is unchanged.

First-reveal, full flicker and all four seam combinations passed. The flicker soak reported zero blanks, partial meshes,
seams or lighting flashes. Both benchmark captures were inspected.

## 2026-12-03, hidden-mesh pre-count elimination

Visible and first-reveal meshes retain exact CPU pre-counts. Hidden prepared revisions use existing output room and the
GPU count/grow path; pending GPU fences now explicitly block publication. This reduced GPU mesh system averages from
about 1.27ms to 0.95ms at near 4 and 1.52ms to 1.03ms at near 6. Settle improved to 1.854/2.155s in these runs.
Whole-frame spikes from other work remain.

The initial experiment failed the flicker oracle before the first-reveal and fence guards were added. The guarded version
passed `gpu_mesh_grow` on Vulkan/OpenGL, all streamed seams, and the full flicker soak with zero blanks, partial meshes,
seams or lighting flashes. Both benchmark captures were inspected.

## 2026-12-03, single settled-light check for GPU grids

All-thread sampling found `chunk_grid_lights_settling` in 5.7% of sampled stacks. The GPU grid path now performs its
post-fetch check once and leaves the mesh queued when lighting is unsettled, rather than recording the race and baking
anyway. Grid averages were 0.64/0.66ms at near 4/6, within a few percent of the prior path: this is a correctness and
code-quality fix, not a claimed speedup. Light-flash, GPU light-view and all four seam combinations passed.

## 2026-12-03, skip unfinished transition plan checks

`chunk_mesh_transition_group` now skips full plan matching for hidden targets with unfinished build/upload tags. Final
publication still checks revisions, lighting, upload completion and group-wide readiness. Near-4 plan checks fell from
587,527 to 319,132 and transition average from 1.30ms to 1.11ms; near-6 fell from 718,881 to 421,971 and 1.52ms to
1.40ms. Mean frames improved from 10.31ms to 10.02ms at near 4 and 11.20ms to 10.46ms at near 6, without reducing
player detail. Settle varies within a few percent. Whole-frame outliers remain from other systems and merge gaps.

`chunk_mesh_commit` passed 25 checks, `chunk_first_group` 3, `lod_light_flash` 26, and `stream_seams` 71 on each
Vulkan/OpenGL CPU/GPU combination. Both benchmark captures were inspected.

## 2026-12-03, two-image Vulkan texture uploads

The retry-once busy-texture path avoided starvation but could still allocate a replacement at a large frame cost. The
new cached-spare path retains the old in-flight image and swaps to a free spare, allocating only when both are busy.

| Near RD, far 24 | Before: uploads / images / texture max | Cached spare: uploads / images / texture max |
|---|---:|---:|
| 4 | 372 / 206 / 8.98ms | 377 / 51 / 0.45ms |
| 6 | 445 / 241 / 10.95ms | 472 / 82 / 0.47ms |

Texture totals fell from 27.17ms to 8.31ms at near 4 and 52.52ms to 10.68ms at near 6. Terrain captures were inspected;
remaining whole-frame outliers are not texture allocation. `texture_update` passed on Vulkan, `texture_update_stress`
completed 63 updates and 63 uploads with one new image on Vulkan, and both stress checks passed on OpenGL.

## 2026-12-02, high-detail radius at far 24

AMD Radeon 780M (RADV Phoenix), release with tests, Vulkan GPU meshing, `perf_terrain`, seed 666, far 24, vertical 3,
six stream moves. Near RD reduces full-detail octree and grid work while retaining the far terrain.

| Near RD | Initial load | Mean settle | Mean frame | P99 frame | Worst frame |
|---|---:|---:|---:|---:|---:|
| 3, current baseline | 7.75–7.79s | 1.86s | 10.28–10.43ms | 17.92–18.22ms | 20.25–20.31ms |
| 2 | 7.330s | 1.721s | 9.83ms | 17.09ms | 18.00ms |
| 1 | 6.967s | 1.560s | 9.09ms | 15.99ms | 16.68ms |
| 1, repeat | 7.000s | 1.581s | 9.23ms | 16.04ms | 18.78ms |

Near RD 1 gives the best typical results and a substantial worst-frame improvement, but not an 11ms guarantee. Its
captures were inspected and show the expected coarser near terrain without border holes. Far 16 measured 2.718s load,
1.033s settle, 7.98ms mean and 16.49ms P99, but still had a 21.68ms outlier: reducing distance alone does not bound the
worst frame. Far-24 CPU meshing had a much slower 7.605s settle but a 7.26ms mean and 11.29ms P99, supporting the
high-detail CPU/grid contribution to the GPU-meshing spikes.

Frame-wait profiling separates actual fence waits from garbage collection and pool resets. One 9.99ms frame wait
contained 9.96ms of fence time; cleanup was negligible in that outlier. The new `--near <n>` argument selects the radius
for further comparisons.

## 2026-12-02, Vulkan texture upload backpressure

AMD Radeon 780M (RADV Phoenix), release with tests, Vulkan GPU meshing, `perf_terrain`, seed 666, far 24, vertical 3.
The baseline trace ran under heavy machine contention, so only its texture-stage counters are compared, not its frame
times. It measured 1,833 uploads and 4.54MB: image work 114.79ms, staging 22.25ms, commands 4.97ms, total 178.51ms,
maximum 3.62ms. Fence waits peaked at 1.57ms. An earlier uninstrumented streaming frame attributed 8.0ms to the upload
system.

Keeping `TextureDirty` until a busy image is free produced these two runs:

| Run | Initial load | Mean settle | Worst streaming frame | Uploads / images / defers | Texture total / max |
|---|---:|---:|---:|---:|---:|
| Deferred busy uploads | 7.619s | 1.845s | 19.50ms | 212 / 48 / 1,979 | 5.36 / 0.38ms |
| Repeat | 7.741s | 1.878s | 19.20ms | 214 / 48 / 1,985 | 5.68 / 0.38ms |

This removes the texture-upload bottleneck found in the trace. Remaining worst frames are meshing, lighting and other
work, so the 11ms whole-frame target is not yet met. `block_frames` passed 9 checks on Vulkan and OpenGL. `water_block`
passed 17 on OpenGL; Vulkan's separate mesh-timing failure reproduced with the new defer decision disabled too.

## 2026-12-02, atomic LOD border revisions against non-atomic streaming

AMD Radeon 780M (RADV Phoenix), release with tests, Vulkan GPU meshing, `perf_terrain`, seed 666, far 24, vertical 3,
six stream moves. The final rows use the ECS 3ms transition budget and skip neighbour revisions only when every touching
voxel value is identical at both LODs. Runs alternate atomic and non-atomic controls; no other workload is claimed.

| Version | Initial load | Mean settle | Mean frame | P99 frame | Worst frame | Transition mean / worst | `BuildMesh` additions |
|---|---:|---:|---:|---:|---:|---:|---:|
| Atomic, cleaned scheduler | 8.063s | 3.433s | 14.91ms | 27.73ms | 30.56ms | 4.73 / 14.2ms | 246,574 |
| Atomic, `ActiveDepth` and readiness cache | 7.727s | 3.148s | 12.59ms | 22.10ms | 23.25ms | 2.78 / 8.1ms | 245,398 |
| Atomic, 3ms budget | 10.164s | 3.246s | 10.24ms | 18.49ms | 21.38ms | 1.64 / 2.9ms | 237,734 |
| Atomic, invariant borders | 10.197s | 1.776s | 9.92ms | 17.30ms | 24.06ms | 0.78 / 2.1ms | 138,678 |
| Atomic, invariant repeat | 10.339s | 1.785s | 9.95ms | 17.77ms | 24.28ms | 0.84 / 2.3ms | 138,729 |
| Non-atomic control | 4.061s | 1.611s | 10.52ms | 16.17ms | 18.41ms | 1.58 / 3.0ms | 134,821 |
| Atomic, distance and age queue | 8.511s | 1.898s | 10.47ms | 18.42ms | 20.05ms | 1.37 / 3.0ms | 144,536 |
| Non-atomic, same queue control | 4.078s | 1.580s | 10.54ms | 15.92ms | 17.84ms | 1.66 / 3.1ms | 134,389 |
| Atomic, owner-filtered queue | 7.965s | 1.854s | 10.26ms | 18.27ms | 18.93ms | 1.21 / 3.0ms | 142,922 |
| Atomic, owner-filtered repeat | 8.032s | 1.860s | 10.35ms | 18.34ms | 22.69ms | 1.20 / 3.0ms | 142,776 |
| Atomic, single ownership gate | 7.751s | 1.859s | 10.43ms | 17.92ms | 20.31ms | 1.18 / 3.0ms | 143,227 |
| Atomic, single gate repeat | 7.787s | 1.863s | 10.28ms | 18.22ms | 20.25ms | 1.16 / 3.0ms | 143,233 |

Using the queue as the sole ownership gate removed two duplicate owner computations per root. Settle is unchanged within
variation, while transition average and initial load improve slightly.

Owner filtering removed 76% of root calls found by the aggregate trace. It improves initial load, settle, transition
average and build count relative to the unfiltered priority queue. The 22.69ms repeat outlier included an 8.0ms texture
upload. Initial-load worst frames of 30.76/35.79ms still need separate profiling.

The distance-and-age queue restores near-camera loading: initial load is about 16% faster than the best previous atomic
run and the worst frame is lower, but mean settle is about 7% slower. Its transition peak remains at the rounded 3ms
target. The non-atomic control is unchanged within run variation. Further work should reduce repeated group checks and
preparation without losing the distance priority.

The final atomic version meets the **3ms worst-transition** target, has only about 3% more `BuildMesh` work and settles
within about 11% of non-atomic. Initial loading is still about 2.5 times slower, and whole-frame outliers remain.
`stream_seams` passed 71 checks on Vulkan GPU, Vulkan CPU, OpenGL GPU and OpenGL CPU meshing; the LOD-invariant fixture
passed 14 checks. `doc/tech/voxel_meshing.md` explains the scheduler and records intermediate runs.

Profiling found `app_gpu_end_system` at 55.1ms with atomic and 57.5ms without, `region_towns_system` at 16.3ms versus
15.9ms, and `chunk_gpu_mesh_system` at 9.0ms versus 10.0ms. Those shared outliers are not atomic regressions. Profiling
changes timing, so use the unprofiled rows for comparisons and the profile only to attribute cost.

Reproduce with separate output directories and `--nobuild` after the first build:

```bash
zox_tst_seed=666 zox_tst_timeout=650 zox_tst_atomic_transitions=1 zox_tst_dir=tst/far24_atomic \
    bash bsh/tst.sh perf_terrain --release --gpu --stress --far 24 --vertical 3 --vulkan --gpu_meshing
```

## 2026-11-21, roads: noise node highways and town waypoint graphs (against de93d4c2c, before road paths)

`perf_stream`, opengl, release with tests, `zox_tst_seed=666 --far 32 --vertical 4 --nosaves --novsync`, cpu meshing,
other sessions' work running (load average 2 to 7). Alternated, base first.

| | base (de93d4c2c) | roads |
|---|---|---|
| a step settles (2 runs) | 2.208s, 2.213s | 2.281s, 2.437s |
| fps average, 1% low (2 runs) | 117.6, 54.2; 115.1, 52.8 | 112.7, 48.4; 109.4, 52.4 |
| frame ms median (2 runs) | 7.84, 8.11 | 8.22, 8.44 |
| with `--profile --profile-ms 12`: fps average, frames over 12ms | 100.6, 385 | 100.2, 301 |
| town systems in the frames over 12ms | 0 | 2 (town_walls 1.7ms, town_map 0.5ms) |

- Within noise: the plain runs read 3-5% slower, the profiled pair level (and fewer slow frames); the town systems
  are in 2 of 301 slow frames.
- Where the time went, in tests: a town's roads 0.04 to 0.17ms (its waypoint graph, once, on a worker); a tunk's
  highways 0.04ms average, 0.06 most (the lattice nodes round it, their regions' towns). The A* version before it
  (f7819671a, not measured this way) sampled the terrain over a grid: 1 to 9ms a town, 3 to 19ms a region.

## 2026-11-20, perf_terrain: terrain alone, cpu against gpu meshing (8443663f7)

`perf_terrain`: a world of only terrain (no player, npcs, hud, particles), a streamer and a fixed camera; release on
the 780M (`--gpu`), `zox_tst_seed=666 --stress`, **two runs each** (both shown). The cleanest terrain numbers here.

| far 8 (vertical 3) | opengl cpu | opengl gpu | vulkan cpu | vulkan gpu |
|---|---|---|---|---|
| load: settled in | 0.59s, 0.56s | 0.57s, 0.59s | 0.57s, 0.56s | 0.56s, 0.57s |
| idle: fps average | 661, 662 | 614, 626 (-6%) | 852, 830 | 834, 840 |
| idle: 1% low | 418, 445 | 429, 427 | 540, 554 | 570, 572 |
| idle: frame ms median, 99th, slowest | 1.49, 1.88, 3.6 | 1.60, 2.00, 4.7 | 1.17, 1.55, 3.1 | 1.18, 1.51, 3.3 |
| stream: a step settles (average) | 0.262s, 0.243s | 0.243s, 0.257s | 0.241s, 0.241s | 0.253s, 0.257s |
| stream: fps average, 1% low | 347-359, 85-87 | 294-298 (-16%), 79-84 | 374-378, 46 | 357-362 (-4%), 48 |
| stream: frames under 30 fps | 0, 0 | 0, 0 | 1, 1 (a 62ms frame) | 1, 1 (a 62ms frame) |

| far 32, vertical 4 | opengl cpu | opengl gpu | vulkan cpu | vulkan gpu |
|---|---|---|---|---|
| load: settled in | 8.35s, 8.25s | **7.58s, 7.56s** (-9%) | 8.37s, 8.25s | **6.78s, 6.84s** (-18%) |
| idle: fps average | 390, 382 | 346, 347 (-10%) | 419, 422 | **457, 455** (+8%) |
| idle: 1% low | 272, 267 | 243, 254 | 299, 311 | 326, 322 |
| idle: frame ms median, 99th, slowest | 2.52-2.58, 3.3, 4.9-5.2 | 2.83, 3.7, 5.9-6.9 | 2.36, 2.9-3.0, 4.2-4.7 | 2.17, 2.8, 4.5-4.6 |
| stream: a step settles (average) | 2.53s, 2.70s | 2.84s, 2.48s | 2.48s, 2.62s | 2.98s, 3.14s (+20%) |
| stream: fps average, 1% low | 57, 56; 42, 41 | 52, 53; 35, 35 | 59, 58; 33, 34 | 59, 57; 35, 34 |
| stream: frames under 30 fps | 0, 0 | 0, 0 | 1, 1 (a 66ms frame) | 1, 1 (a 66ms frame) |

- Loading: gpu meshing loads a big world faster, vulkan 18%, opengl 9%; the same at far 8.
- Idle: vulkan gpu draws far 32 8% faster than cpu meshes, level at far 8; opengl gpu draws 6-10% slower (its draw
  isn't split, every chunk's indirect draw from the main thread).
- Streaming: level at far 8; at far 32 vulkan gpu settles steps 20% slower here (perf_stream, with the game around
  it, had it 12% faster: different land, the player's streamer), opengl about level; opengl gpu streams at 16% fewer
  fps at far 8.
- Every vulkan stream had one 62-66ms frame, cpu meshing too: not gpu meshing's, to look into.

## 2026-11-20, gpu meshing on both backends (doc/plans/gpu_meshing.md)

Release builds on the 780M (`--gpu`), `zox_tst_seed=666 --stress --nouis`, one run each, `--gpu_meshing` for the gpu
columns (solid chunk meshes on the gpu, water on the cpu), at 56b15125d (parallel gpu draw, grids uploaded new).
How to read them: [tests.md](tests.md) "Reading the perf numbers". Diffs: `bash bsh/compare_meshing.sh [--vulkan]`.

**Idle rendering** (`perf_idle`: 8 seconds standing still once streaming settles)

| far 8 (vertical 3) | opengl cpu | opengl gpu | vulkan cpu | vulkan gpu |
|---|---|---|---|---|
| frames in 8s | 2998 | 2907 | 3277 | 2984 |
| fps average | 375 | 363 (-3%) | 410 | 373 (-9%) |
| fps 1% low | 241 | 237 | 273 | 166 |
| frame ms median | 2.63 | 2.74 | 2.41 | 2.48 |
| frame ms 99th | 3.45 | 3.73 | 3.09 | 4.85 |
| frame ms slowest | 6.52 | 5.53 | 6.24 | 14.41 |

| far 32, vertical 4 | opengl cpu | opengl gpu | vulkan cpu | vulkan gpu |
|---|---|---|---|---|
| frames in 8s | 1969 | 1713 | 2261 | 2030 |
| fps average | 246 | 214 (-13%) | 283 | 254 (-10%) |
| fps 1% low | 180 | 160 | 180 | 155 |
| frame ms median | 4.02 | 4.65 | 3.49 | 3.71 |
| frame ms 99th | 5.07 | 5.69 | 4.93 | 5.96 |
| frame ms slowest | 6.03 | 7.34 | 7.81 | 8.69 |

**Stream remeshing** (`perf_stream`: the player steps a chunk at a time, 6 steps, every frame while it streams)

| far 8 (vertical 3) | opengl cpu | opengl gpu | vulkan cpu | vulkan gpu |
|---|---|---|---|---|
| a step settles: average (fastest, slowest) | 0.243s (0.231, 0.273) | 0.275s (0.254, 0.300) | 0.255s (0.236, 0.292) | 0.254s (0.239, 0.289) |
| frames | 162 | 167 | 164 | 163 |
| fps average, 1% low | 111, 54 | 102, 51 | 107, 52 | 107, 58 |
| frame ms median, 99th, slowest | 8.4, 18.0, 18.7 | 9.4, 18.4, 19.8 | 8.9, 18.9, 19.1 | 9.0, 17.1, 17.4 |
| frames under 60 fps, under 30 | 6, 0 | 6, 0 | 8, 0 | 4, 0 |

| far 32, vertical 4 | opengl cpu | opengl gpu | vulkan cpu | vulkan gpu |
|---|---|---|---|---|
| a step settles: average (fastest, slowest) | 2.29s (1.59, 4.29) | **1.97s** (1.32, 4.22) | 2.06s (1.51, 4.16) | 2.14s (1.27, 4.45) |
| frames | 587 | 516 | 587 | 516 |
| fps average, 1% low | 43, 25 | 44, 30 | 48, 31 | 40, 25 |
| frame ms median, 99th, slowest | 22.0, 37.2, 42.6 | 22.3, 33.1, 33.7 | 20.4, 31.3, 32.8 | 24.3, 35.4, 44.3 |
| frames under 60 fps, under 30 | 586, 30 | 515, 5 | 586, 0 | 515, 20 |

| `terrain_meshing_view` diff, cpu against gpu | opengl 0.051 | vulkan 0.034 |
|---|---|---|

**Vulkan, repeated runs** (76c5f2b3f: its spawn arrow's particles still alive during perf_idle, both lower than
above for that). Single runs swung up to ~10%: the far 8 -9%, its 14ms frame and far 32's -10% above were noise.

| vulkan | cpu meshing | gpu meshing |
|---|---|---|
| idle far 8: fps average (3 runs) | 324, 319, 337 | 320, 327, 329 |
| idle far 8: 1% low, slowest frame | 234-248, 5.1-7.6ms | 226-261, 4.9-5.9ms |
| idle far 32, vertical 4: fps average (2 runs) | 271, 275 | 272, 265 |
| idle far 32: 1% low, frame ms median | 197-211, 3.62-3.68 | 202-215, 3.67-3.76 |
| streaming far 32: a step settles (2 runs) | 2.02s, 1.98s | **1.76s, 1.74s** (-12%) |
| streaming far 32: fps average, 1% low | 48.5-49.3, 31.2-31.8 | 48.5-49.1, 32.0-32.2 |
| streaming far 32: frames under 30 fps | 0, 0 | 0, 0 |

- Streaming: gpu meshing now matches cpu on both backends at far 8, and at far 32 opengl's settles 14% sooner with
  fewer slow frames (5 under 30 fps against 30); vulkan's about matches.
- Idle: gpu meshes draw 3-13% slower (a face per voxel: more triangles than the cpu's merged quads, merging is
  planned); vulkan gpu at far 8 has a 14ms frame and a lower 1% low (166 against 273), to look into.
- Fixed on the way: vulkan streamed ~3x slower (grids written into a buffer still read: vulkan copied its old 39KB
  first, 0.18ms a mesh), far lods at depth 0 never meshed (dcc37b440, c8443a1b7), the gpu draw ran on the main thread
  only (now recorded in parts on vulkan's workers).

## 2026-11-20, after render textures, the alpha and particle fixes (174843555 and on)

Machine: deusmini, Ryzen 9 7940HS, Radeon 780M (radv, mesa 26.2), 60GB. Release builds, `--novsync`, post processing
on (the game's default), seed 666, load average ~4 (other sessions' work).

| perf_idle | opengl | vulkan |
|---|---|---|
| far 8 (~465 chunks, ~460 instances) | 275, 272, 269 (**272**) | 248, 265, 261 (**258**, -5%) |
| far 32 (~2300 chunks, ~340 instances) | 187, 160, 181 (**176**) | 244, 238, 240 (**241**, +37%) |

- Vulkan wins where draws pile up (far lods: chunks recorded on 8 threads), and is a little behind at near
  distances, where the frame is mostly the game's systems.
- Before the particle fix vulkan's far 8 was 136 to 249 a run: each frame's particle buffer copied gpu memory back.

| backends, real gpu | screenshot | diff | noise opengl | noise vulkan |
|---|---|---|---|---|
| sky_clouds | sky_clouds.ppm | 0.0155 | 0.0495 | 0.0494 |
| model_views | model_views.ppm | 0.0001 | 0.0309 | 0.0309 |
| instance_views | instance_views.ppm | 0.0001 | 0.0309 | 0.0309 |
| particles_render | particles_render.ppm | 0.0569 | 0.0812 | 0.0816 |
| lines_render | lines_render.ppm | 0.0482 | 0.0749 | 0.0744 |
| underwater | underwater.ppm | 0.0600 | 0.0726 | 0.0722 |
| screenshot | screenshot.ppm | 0.0140 | 0.0780 | 0.0784 |
| body_views | body_views.ppm | 0.0108 | 0.0637 | 0.0637 |
| font_glyphs | font_glyphs.ppm | 0.0669 | 0.0210 | 0.0215 |
| gpu_mesh_views (compute) | gpu_mesh_views.ppm | 0.0114 | 0.0629 | 0.0629 |
| gpu_light_views (compute) | gpu_light_views.ppm | 0.0004 | 0.0365 | 0.0365 |

- All alike. The larger diffs are the scene moving between runs (npcs, particles), and font_glyphs' backdrop, a
  texture of random colours (not seeded).

## 2026-11-20, earlier the same day (doc/plans/vulkan.md has each step)

| perf_idle far 32 | opengl | vulkan |
|---|---|---|
| first draws, no post processing | 249, 255 | 236, 239 |
| slabs | 211 | 226 (a different scene) |
| recording on 8 threads, no post processing | 174, 173, 147 (165) | 242, 195, 204 (214) |
| render textures, post processing on | 183, 193, 188 (188) | 247, 219, 213 (226) |
