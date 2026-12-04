# Heavy Systems and Frame Restraints

Terrain streaming is a real-time scheduling problem: the world asks for generation, lighting, meshing, uploads, entity
spawns and deletion together, but a Quest 3 frame at 90 FPS allows only **11.1ms total**. A system can have a small
average and still cause a visible dip when many entities become ready in the same frame.

The goal at near 4 / far 16 is not merely a high average FPS. It is fewer frames over 11.1ms, bounded worst frames,
acceptable loading/settle latency and no reduction in world detail. Desktop Vulkan measurements are useful proxies;
final acceptance requires Quest 3 hardware.

## Where the time goes

A repeated far-16 desktop proxy run with intermediate main-thread caps and the 2ms flood cap measured:

- **7.89ms average frame:** 5.41ms systems, 1.98ms Flecs merges and 0.50ms other work.
- **17.45ms P99** and **19.05ms worst frame**: still above the Quest-90 target.
- **155 of 492 frames over 11.1ms** during streaming.
- The largest individual systems in slow frames were usually GPU grid preparation, light flooding, atomic transitions
  and GPU mesh submission. Large gaps between systems and merge bursts also matter; a per-system cap cannot fix those.

At far 24/32 the same work scales with more columns, chunks, materials and mesh revisions. Higher distance should not
be claimed as supported merely because idle FPS is high.

## Current restraints

| Work | Thread/phase | Restraint | Important qualification |
|---|---|---|---|
| Terrain spawn/LOD queue | Main, streaming | 2ms and 8 spawn/LOD updates per frame | Distance-only updates are outside this budget; new work causes later generation/mesh cost |
| Atomic mesh transitions | Main, camera phase | 2.0ms, reduced from 3.0ms | One group can overshoot the check; unfinished groups continue next frame |
| Terrain GPU grid fill | Workers | 3.0ms per worker invocation | Each worker has its own budget; total CPU time can exceed one frame's wall time |
| Terrain GPU upload/dispatch | Main, GPU phase | 1.5ms, reduced from 2.0ms | One mesh's upload/dispatch can cross the cap before the next check |
| Vox model meshing | Workers | 3.0ms per worker invocation | Separate from terrain GPU grid work |
| Light flooding | Workers | 2.0ms per worker invocation | Checks elapsed time every 256 flood steps; repeat runs measured 2.2–2.3ms maxima |
| Sunbeam generation | Workers | 3.0ms per worker invocation | Checks every 64 beams; tightening it can leave distant chunks dark longer |
| CPU terrain meshing | Workers | 1 mesh per system call when process skips are enabled | **Per call, not per frame**; table count and worker splitting determine throughput |
| CPU smooth lighting | Workers | 1 mesh per system call when process skips are enabled | Same per-call qualification as CPU meshing |
| Column/chunk unloading | Main, spawn phase | 64 chunks per frame plus one final stack | Neighbour unlinking and Flecs deletion merges are part of the real cost |
| Terrain NPC spawning | Main, spawn phase | 4 NPCs per frame globally | Each NPC also spawns stats, body, skeleton and UI descendants |

Vulkan texture replacement avoids allocating while an image is in flight and keeps one spare image. It does not have a
single terrain-wide millisecond cap. Rendering itself is GPU/workload bound rather than governed by these CPU budgets.

Flecs merges have no millisecond cap. Adds, removes, sets, deletes and observer notifications are applied at pipeline
merge points. Limiting an upstream system can reduce merge pressure indirectly, but the merge timer must be measured
separately; observer time is already included and must not be counted twice.

## What a budget does and does not do

A budget **spreads existing work over more frames**. It does not remove octree reads, light propagation, allocations,
GPU commands or ECS structural changes. Consequently:

- Tighter caps can reduce a spike while increasing initial load and stream settle time.
- A loose cap can finish work sooner but coincide with another heavy phase and exceed 11.1ms.
- A cap is checked between units of work. One large mesh, group, upload or light step can overshoot it.
- Per-worker budgets run concurrently. Four workers each using 3ms is 12ms of CPU work, though wall time depends on
  scheduling and dependencies.
- Per-call item caps are not global limits. Flecs may invoke a system for multiple tables and split work across threads.
- Moving work to another phase or thread is not automatically a frame-time improvement. The critical path and merge
  cost must move down too.
- Budgets are each system's own, per thread (`zox_sys_budget` keeps them in `__thread` statics), so nothing bounds
  their sum. On the Edge2 headless proxy the slow streaming frames were 17–18ms of systems with none over 6ms: smooth
  lights, flooding, sunbeams, transitions and map generation all spending in the same frame. A shared frame deadline
  (stop starting items 6ms into the frame) cut P99 about 2–4ms but tripled the initial load, and starved a debug build
  entirely, since its frames are always past it; rejected (experiments.md). A deadline needs a guarantee that scales
  with the device, not a fixed time.

This is why budget tuning is not a substitute for algorithmic work. Fewer material traversals, fewer redundant plan
checks, better queue priority, fewer table moves and less upload allocation reduce the total work; caps only schedule it.

## Measured far-16 budget experiment

The desktop control used 3.0ms transitions and 2.0ms GPU submission: approximately 8.05ms mean, 18.54ms P99,
20.01ms worst, 0.917s settle, and 183/475 frames over 11.1ms.

Two experiments followed:

| Caps | Result | Decision |
|---|---|---|
| Transition 1.5ms, GPU 1.0ms | Mean 7.15ms, P99 17.20ms, worst 18.96ms; 106/572 frames over 11.1ms. Settle 1.036s and load +11% | Too much loading regression |
| Transition 2.0ms, GPU 1.5ms | Two runs: mean 7.68/7.86ms, P99 17.54/17.43ms, worst 19.11/19.48ms; settle 0.952/0.973s and about 5–7% higher load | Kept after exact GPU faces, all four seam paths and lighting validation |
| Flood 2.0ms, sunbeams kept at 3.0ms | Two runs: flood maxima 2.3/2.2ms, mean 7.81/7.89ms, P99 17.83/17.45ms, worst 19.68/19.05ms; settle 0.941/0.938s | Kept after focused lighting/seam checks and a clean 9-check moving rerun; an earlier moving failure did not reproduce |

A separate 2.0ms GPU grid-worker cap was rejected: its measured maximum remained 3.2ms, settle reached 1.040s and load
rose about 14%. A single grid fill can exceed the outer budget, so this spike needs less work per fill or explicit
subdivision rather than a smaller cap around the whole fill.

Skipping all disabled LODs in atomic rebuild triggers reduced total work rather than rescheduling it. Two far-16 runs
measured 6.94/6.81ms mean, 14.45/14.34ms P99, 16.77/15.74ms worst and 0.811/0.798s settle. BuildMesh additions fell
from about 87k to 53–54k and MeshDirty additions from about 79k to 54k. However, this broad skip also omitted selected
preparing meshes and failed moving tests with 128/184 seam cells, so it was rejected.

A narrowed experiment skipped only disabled meshes that were **not** their material's `PreparingMesh`; legacy streaming
was unchanged. One far-16 run measured 6.90ms mean, 15.22ms P99, 15.53ms worst and 0.815s settle, and its focused
6-check cached/preparing/legacy fixture passed. Three moving runs still failed with 1, 8 and then 96 seam cells, so the
candidate was fully reverted despite the benchmark gain. These results are a warning not to accept reduced churn without
repeated moving correctness runs.

Neither configuration reaches stable Quest 90. The next slow-frame targets are the 3ms worker grid/light budgets,
roughly 2ms merges and multi-millisecond gaps outside the reported system spans. Do not keep tightening caps solely to
make one system report a smaller maximum while work accumulates elsewhere.

## Rules for changing a restraint

1. Profile release builds on the real GPU with seed 666, near 4, far 16, vertical 3 and six stream moves. Record mean,
   P99, worst, frames over 11.1ms, load, settle, system averages/maxima and merge commands.
2. Repeat runs. A sub-0.1ms difference is noise until demonstrated otherwise. Compare the same machine state.
3. Check idle time as well as streaming. New tags or queries must not scan every settled chunk to save work only while moving.
4. Keep state and scheduling in ECS with clear ownership. Avoid new global or stack-cache machinery for marginal gains.
5. Do not reduce near detail, render distance or lighting quality to claim a frame-time win.
6. Reject starvation: sunlight, uploads, mesh counts and atomic groups must still finish. Test first reveals and pending fences.
7. Run exact mesh oracles, all Vulkan/OpenGL CPU/GPU seam combinations for meshing changes, lighting regressions and the
   moving flicker scenario. Static seams alone do not cover transition ordering.
8. Revert neutral or unproven changes. Record both accepted and rejected values in [experiments.md](experiments.md).

## Measurement commands

```bash
zox_tst_seed=666 zox_tst_timeout=650 zox_tst_dir=tst/heavy_far16 \
    bash bsh/tst.sh perf_terrain --release --gpu --stress \
    --near 4 --far 16 --vertical 3 --vulkan --gpu_meshing

bash bsh/tst.sh terrain_gpu_mesh --release --vulkan --gpu_meshing
bash bsh/tst.sh lod_light_flash --release --vulkan --gpu_meshing
bash bsh/tst.sh chunk_mesh_flicker --release --vulkan --gpu_meshing
```

Use `ZOX_PROFILE_TABLES=1` in a debug build for table-creation diagnostics. `ZOX_SAMPLE=<absolute path>` samples the
main thread and `ZOX_SAMPLE_ALL=1` includes workers. See [experiments.md](experiments.md) for profiling caveats and
historical attempts, and [chunks.md](chunks.md) for the terrain pipeline and correctness invariants.
