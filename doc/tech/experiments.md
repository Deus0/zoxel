# Engine performance experiments

A short record of measured optimization attempts. Keep both accepted and rejected approaches: an average improvement that
moves work onto an already-busy thread is not necessarily a frame-time improvement. Historical timings are evidence for
choosing the next experiment, not substitutes for new measurements.

## Measurement protocol

- Use a release build with tests, seed 666, Vulkan GPU meshing and the real GPU. Use the same machine state for controls.
- Stream six moves with `perf_terrain`. Quest-90 dip comparisons use near 4, far 16, vertical 3 and an 11.1ms frame
  budget; scaling comparisons use near 4–6, far 24. Near 1 is diagnostic only. Record initial load, settle, mean, P99,
  worst frame and frames over 11.1ms, plus the relevant system's average and maximum. Desktop results are proxies until
  repeated on Quest 3 hardware.
- Run focused correctness tests and `stream_seams` on Vulkan/OpenGL with CPU/GPU meshing for meshing changes. Inspect
  actual captures. `stream_seams` is a manual fixture that calls `chunk_neighbors_rebuild_sides` itself: a change to
  the streaming path (`stream_tunk_distance`) needs the soaks, `stream_seams_world` and `chunk_mesh_flicker`, several
  runs each against the unchanged code (the flicker soak fails some runs on master too, doc/bugs.md). Texture tests must not read back the screen during the starvation-sensitive part of the loop.
- Reject changes that only relabel a wait, lower quality without approval, or trade a small frame improvement for a
  material load/settle regression.
- Repeat runs before accepting sub-0.1ms differences. Do not add new cached state outside ECS for a marginal gain;
  stack-local batch caches still need explicit ownership and a demonstrated benefit.

- Without a desktop GPU (the Khadas Edge2 has no Vulkan driver; llvmpipe takes ~150ms to draw an idle far-8 frame) the
  headless build measures the CPU side alone: generation, lighting, CPU meshing, transitions and Flecs merges, no
  rendering. Its numbers are a proxy for the shared CPU cost, not for GPU meshing's grid fills or Vulkan uploads:

```bash
zox_extra_dflags="-Dzox_tests" bash bsh/build.sh zoxel --release --headless --out tst_headless
cd bin/tst_headless && zox_tst_seed=666 ./tst_headless.bin --tst perf_terrain --autostart --nosaves \
    --near 4 --far 16 --vertical 3
```

```bash
zox_tst_seed=666 zox_tst_timeout=650 zox_tst_dir=tst/far24_near4 \
    bash bsh/tst.sh perf_terrain --release --gpu --stress --near 4 --far 24 --vertical 3 --vulkan --gpu_meshing
```

## Terrain scheduling and meshing

| Experiment | Evidence | Decision |
|---|---|---|
| Filter non-owner roots while filling the transition queue | Root calls fell 75%; transition average reached 1.20–1.21ms | Kept in `dfa6e8ad7` |
| Make the queue the sole ownership gate | Removed two duplicate owner computations; transition average 1.16–1.18ms | Kept in `aef06c2db` |
| Move CPU face counting into worker grid generation | Main average reached 0.79–0.82ms, but worker peaks reached 3.5ms and whole frames 21.4–22.6ms | Rejected: worse critical path |
| Interior-only direct-offset face count | Exact outputs passed, but no proven frame gain; one worst frame was 20.27ms | Rejected |
| Reuse grid allocations within worker batches | Correct, but grid averages remained about 0.67/0.70ms at near 4/6 | Rejected as unproven complexity |
| Batch light-queue removals under one lock | Light averages stayed about 0.20–0.21ms, with no worst-frame gain | Rejected: locking was not the hotspot |
| Iterate `ChunkLinks` instead of Flecs children for queue construction | Queue average rose to 1.34ms from about 0.4ms | Rejected: pointer chasing cost more |
| Remove duplicate dirty/distance lookups in queue construction | Near-6 queue and transition times stayed about 0.49/1.40ms | Reverted as neutral |
| Optional mutable chunk-material array cache | The release spawn path crashed; it also needed a thread-safe lifecycle | Rejected and reverted |
| Move queue/transition/hold to the main-thread camera phase | Pipeline merges return to 11; benchmark merge calls fall 12 to 10 with comparable or better typical frames | Kept in this change |
| Cap main transition/GPU submission at 1.5/1.0ms | Far-16 mean reached 7.15ms and frames over 11.1ms fell to 106/572, but settle rose 13% and load 11% | Rejected: too much loading regression |
| Cap main transition/GPU submission at 2.0/1.5ms | Two far-16 runs: mean 7.68/7.86ms, P99 17.54/17.43ms, worst 19.11/19.48ms, settle 0.952/0.973s; frames over 11.1ms fell from 183/475 to 152/507 and 155/503 | Kept in `28e00a1b7` after exact GPU faces, all four seam paths and lighting validation; see `heavy.md`, with about 5–7% higher load |
| Cap GPU grid workers at 2ms | Grid maximum stayed 3.2ms; far-16 P99/worst worsened to 18.63/20.64ms, settle reached 1.040s and load rose about 14% | Rejected: a single fill overshoots the outer cap; reduce or subdivide fill work instead |
| Separate flood/sunbeam budgets and cap flooding at 2ms | Two far-16 runs measured flood maxima 2.3/2.2ms, mean 7.81/7.89ms, P99 17.83/17.45ms, worst 19.68/19.05ms and settle 0.941/0.938s | Kept in `9d42ae50e` after focused lighting/seam checks and a clean 9-check moving rerun; sunbeams stay at 3ms to avoid distant-light starvation |
| Skip all disabled LODs in atomic rebuild triggers | Two far-16 runs reached 6.94/6.81ms mean and 16.77/15.74ms worst, with BuildMesh additions down about 38%, but moving tests failed with 128 and 184 seam cells | Rejected broad skip: it also skipped selected preparing meshes |
| Skip only unselected cached LODs, preserving `PreparingMesh` rebuilds | One far-16 run: 6.90ms mean, 15.22ms P99, 15.53ms worst and 0.815s settle; focused cached/preparing/legacy fixture passed 6 checks. Three moving runs failed with 1, 8 and 96 seam cells | Rejected and reverted despite the benchmark gain; repeated moving correctness is mandatory |
| Initialize new chunks with open `ActiveDepth` | Near-4 material calls fell from about 3.13M to 1.44M; near 4/6 load reached 7.14/8.23s | Kept in this change |
| Reuse group material arrays across readiness/commit | Material calls fell only about 4%; transition stayed 1.10ms | Reverted as neutral |
| Combine light read/write into one lock section | Light averages remained about 0.21ms, with no worst-frame improvement | Reverted as neutral |
| Cap atomic commits at 64 groups per frame | Near-1 settle stayed 1.57s, but P99 stayed 16.13ms | Rejected as ineffective |
| Cap atomic commits at 32 groups per frame | Initial load rose from about 7.0s to 9.25s | Rejected: loading regression |
| Skip plan matching for targets with unfinished build/upload tags | Near 4/6 plan checks fell 46%/41%; transition averages became 1.11/1.40ms without reducing detail | Kept in `fcd112729` |
| Skip CPU pre-counts for hidden revisions with existing room | GPU mesh averages reached 0.95/1.03ms at near 4/6; first reveals still pre-count and pending fences block publication | Kept in this change after flicker tests caught the missing guards |
| Cache GPU lighting bit masks with their solidity table | GPU mesh averages improved about 0.08ms and both GPU-light tests plus all static seam paths passed, but two moving runs failed with LOD seams; the unchanged control then failed with the same 8-cell seam | Initially reverted for isolation; retested with the restored active-mesh oracle below |
| Cache GPU material draw/hide masks per manager and material | Single far-16/far-24 runs suggested 0.05–0.09ms submission gains, and exact Vulkan/OpenGL oracles plus GPU seams passed | Reverted after review: differences were not repeated enough to exceed noise, and the stack-local cache state was not justified |
| Retest lighting masks together with material masks | Single combined runs suggested another 0.02–0.05ms submission gain and exact active-mesh oracles passed | Reverted after the same review; do not retain unproven stack-local cache complexity |
| Check neighbour-light settling once after fetch and leave the mesh queued when unsettled | Performance approximately neutral; avoids knowingly baking a grid during the detected race | Kept in `d7b35af29` as correctness/code quality |
| Remove duplicate voxel clear after smooth-grid `calloc` | Exact GPU-light and active-mesh tests passed; grid average remained about 0.63ms | Kept as data-equivalent simplification, with no frame-time claim |
| Remove both settled render dirty-state components | Idle fell 1.90 to 1.76ms, but commands rose 970 to 1078 and streaming P99 rose 19.35 to 23.47ms; distance dirty alone moved 57,354 times | Rejected: structural churn regressed streaming |
| Remove only settled `RenderDepthDirty` | Near 4/far 24 idle fell 1.90 to 1.72ms; streaming stayed 9.95 versus 9.82ms, with comparable P99/worst frames and settle 1.732 versus 1.850s. Far 32 reached 11.35ms mean and 3.061s settle, from 11.73ms and 3.361s | Kept in `138f7221a` |
| Cache repeated transition lookups | Near-4 queue average fell 0.46 to 0.39ms; transition stayed 1.12ms. Mean frame and settle were 9.94ms and 1.714s, with no far-32 regression beyond run variation | Kept in `060f6ed6a` |
| Skip completed plan matches after a group starts waiting | Plan checks fell about 10%/9% at near 4/far 32, but the moving test caught 8 missing seam cells at an LOD boundary: a completed target kept a stale plan as its group changed | Rejected and reverted; match completed plans throughout the wait |
| Include changing neighbours at pending depth, then also hold visible meshes until neighbour swaps settle | A focused same-LOD/changing-neighbour fixture reproduced the group omission, but the full moving test worsened from an intermittent 8-cell seam to 127 and then 1072 cells | Rejected and reverted; hidden swaps and active in-place rebuilds need one coherent fix |
| Ignore unowned active plans, extend holds alone, or force every prepared target disabled | Diagnostics found asymmetric active plans and a visible mesh owned by another group, but these local guards respectively produced 1,700 internal faces, left a seam, or produced 1,667 missing cells | Rejected and reverted; retain the richer seam diagnostics and trace activation/ownership together |
| Make ownership scalar writes immediate and skip zero-owner plans in the same pass | The focused deferred-write check passed, but the full moving test produced 1,530 missing seam cells | Rejected and reverted: scalar ownership alone does not make deferred group publication atomic |
| Split scalar GPU count reading from full mesher construction | `gpu_mesh_lights` passed 13 checks, but count readback did not register among the meaningful system costs and no frame-time gain was measured. `terrain_gpu_mesh` had 212–214 reference mismatches in both variant and unchanged control | Rejected as unproven complexity; the mismatches came from comparing cached revisions and were fixed in the fixture |
| Replace four terrain mesh work tags with atomic bits in core `Busy`, removed by end-of-frame cleanup | Commands fell 769 to 551/565 and merges 1.98 to 1.55/1.53ms, but systems rose 5.32 to 6.02/5.74ms. Two runs measured 8.15/7.77ms mean and 24.57/18.99ms worst against 7.80/19.32ms; settle was 1.027/0.957s against 0.935s. Exact GPU faces and 71 static seam checks passed after fixing zero-to-upload removal | Rejected: broad byte queries returned the merge saving in system time and did not approach the 4ms worst-frame target. Keep the per-worst-frame table profiler; do not retain the state conversion |
| Combine the three 27-neighbour voxel/light fetch passes | Setup's single-mesh maximum fell 1.37 to 0.51ms, but total setup was 1368.07ms against 1344.93ms. Mean/worst was 7.76/19.52ms against the instrumented control's 7.64/19.02ms, and grid average 0.64 against 0.60ms | Reverted as no clear overall win; do not stack later experiments on it. Stage totals also measured fill 1080.47ms, borders 523.05ms and packing 92.86ms |
| Skip unselected cached revisions at build execution rather than at rebuild triggers | The cached/preparing commit fixture passed 25 checks, but the first moving run produced widespread hidden faces and stalled. Active meshes no longer had rebuild work while their cached neighbours' border data stayed stale | Rejected and reverted: moving the same skip from trigger time to build time does not fix cached-revision ordering. Do not retry this optimization without a new border-readiness design |
| Use one nullable lookup instead of `has` + `getv` in light-settling checks | Settling fell 677.77 to 620.68ms and setup 1358.49 to 1290.84ms, but mean/worst was 7.88/19.18ms against 7.60/19.54ms and grid average 0.62 against 0.60ms. Lighting passed 26 checks | Reverted as no clear frame-time win; detailed setup totals are fetch 324.80ms, settling 677.77ms, block lights 151.63ms and depths 204.28ms |

## Streaming worst frames on the Edge2 headless proxy (2026-12-04)

Khadas Edge2 (RK3588S: 4 A76 and 4 A55 cores, closer to a Quest 3's CPU than the desktop proxy), the headless release
build, near 4, far 16, vertical 3, seed 666, six moves, CPU meshing (headless has no compute). Two control runs:
mean 9.03/9.20ms, P99 21.3/23.5ms, worst 32.1/36.4ms, 360/438 frames over 11.1ms, steps settling in 10.7/10.9s,
load 30–34s. Slow frames had 17–18ms of system time with no system over 6ms (smooth lights, light flood and sunbeams,
the transition scheduler, town and height maps), plus merges of 3.6–6.8ms for 350–535 adds, mostly `BuildMesh`.

| Experiment | Evidence | Decision |
|---|---|---|
| Skip `chunk_neighbors_rebuild_sides` as a tunk's lod starts changing, with atomic transitions (`stream_tunk_distance`): a shown neighbour mesh is replanned at the depth the chunk still draws, so its faces come out the same, and the swap's group prepares the replacement | Two runs each: steps settled in 7.09/7.09s against 10.73/10.89s, frames over 11.1ms 190/206 against 360/438, mean 8.30/8.34ms against 9.03/9.20ms; P99 24.8/24.3ms and worst 33.5/35.2ms (no better). `stream_seams_world` passed (CPU, 11 steps, 0 seams). `chunk_mesh_flicker` failed 5 of 6 runs and 4 of 4 more (missing seam cells in 4), against 3 of 6 for the control | Rejected then; kept later with the border heal below. The rebuild also replanned shown meshes that were built with an open border against a chunk mid swap, healing some of the first-reveal hidden faces |
| Planless builds read the depth a neighbour shows (`chunk_border_depth`), not open while it's mid swap | `chunk_mesh_flicker` 1 of 6 passed: the remaining stable hidden faces were planned builds that read a neighbour open while it showed nothing | Kept as part of the next row; not enough alone |
| Heal borders after a chunk's shown meshes change: builds record the six depths they read (`MeshBuiltBorder`), and a frame after `ChunkShownChanged` neighbours' shown meshes that read another depth rebuild (`chunk_border_heal_system`) | `chunk_mesh_flicker` 10 of 10 passed with 0 stable hidden faces and 0 seams (5 with the lod start rebuild, 5 without, plus one more without). With the heal, two runs each: skipping the lod start rebuild settled steps in 10.13/10.01s against 13.75/13.70s, 211/226 frames over 11.1ms against 413/381, mean 8.49/8.56 against 8.87/8.94ms, P99 23.5/24.1 against 20.5/21.0ms, worst 32.8/34.7 against 31.7/29.2ms, load 30–31s both | Kept, with the lod start rebuild skipped: against the original code 45% fewer frames over 11.1ms and the hidden face bug fixed; the P99 rose 1–3ms, as the same work packs into fewer frames |
| Defer a group's commit a frame when one of its chunks borders a chunk committed earlier in the same frame (its `ActiveDepth` and `ChunkDrawRevision` writes are deferred, so both groups planned each other as open) | `chunk_mesh_flicker`: control 2 of 4 failed (64 and 1024 stable hidden faces), with the skip above 5 of 5 | Rejected and reverted: no change in the failure rate; the same-frame race isn't the cause |
| A shared frame deadline: budgeted systems (`zox_sys_budget_spent`) and the count-capped mesh and smooth-light builders stop starting items once the frame is 6ms in, each thread still doing one | Two runs: P99 22.73/22.06ms against 27.20/24.49ms, frames over 11.1ms 208/183 against 319/203, mean 8.11/7.93ms against 9.15/8.47ms, settle unchanged; worst 36.2/30.7ms. Initial load 96.6/100.1s against 33.8/31.5s | Rejected: a frame always past the deadline (loading, a debug build, software rendering) starves every budgeted system; the debug `stream_seams_world` never finished loading |
| The same deadline at 8ms, or with half of each system's own budget always allowed (a floor) | One run each: 8ms P99 21.50ms, load 33.1s, but a 47.9ms frame (a 13.2ms gap at the merge before `transform3_children_system`); 6ms with the floor no better than the control (P99 23.93ms); 8ms with the floor P99 22.76ms | Not kept: within run to run noise (the control's P99 ranged 21.3–27.2ms), the same starvation risk on a slower device |
| Queue the lod transitions from a query of `ChunkLodDirty` chunks, not a walk over every child of the terrain with a lookup each (`chunk_mesh_queue_system`); ties sorted by entity | The walk was ~1,050 main-thread samples over 2,272 stream frames (~0.9ms a frame, 2.9ms in a slow one), all `ecs_has_id`/`ecs_get_id`/`ecs_is_alive`. The query version measured the same: the queue system was still 11.5% of main-thread stream samples (13.5% before), its time in `ecs_get_id`/`ecs_is_alive`/`ecs_has_id` from `chunk_transition_owns` (each swapping chunk's six neighbours, every frame), not the walk. `chunk_transition_queue` and `stream_seams_world` passed | Reverted as no gain. The next target is the ownership check and the scheduler's revisits, below |

Sampler notes (`ZOX_SAMPLE`, main thread, the stream's frames only, the test's own `zox_tst_chunks_busy` walk left out:
it was 48% of all samples, its time is already excluded from the frame times):

- Slow stream frames (14ms or more): 29% in the Flecs merge, mostly `flecs_commit` table moves (12%) and emits (15%);
  24% waiting on workers; 6% the transition queue walk above; 3% pipeline rebuilds; observers under 5%.
- The transition scheduler's own time is lookups too: `ecs_children_w_rel` (each chunk's materials and their meshes)
  about a fifth, `chunk_mesh_group_collect` (its border invariance check reads six voxel faces each visit) a tenth.
  It visits roots ~40 times per commit (585,870 roots, 15,974 commits), and checks a border's invariance (a face of
  voxels read at two depths) ~92 times per commit (1,477,920 checks): those results only change with the root's voxels
  or depths, so they're the first thing to keep (in ECS, invalidated by the voxel dirty states) if the scheduler is
  made cheaper.
- The whole-frame numbers are useless while another build runs on the machine: three runs under a parallel compile
  measured means of 11.2–12.1ms and 847–1178 frames over 11.1ms for code no slower. Compare a system's share of the
  sampler's main-thread samples instead, or check `uptime` before trusting a run.
- `wfc_generate` (in `model_wfc_node_event`, an `OnAdd` observer, so inside a merge on the main thread) took 3.1s in
  one frame at the realm's start: the known load hitch, not a streaming one.

## Vulkan texture uploads

- Busy uploads originally stayed dirty every frame. This removed allocation spikes but could starve a texture that was
  always in use.
- Retry-once replacement avoided starvation but produced 8.98/10.95ms texture maxima at near 4/6.
- Cached spare images preserve the in-flight image and swap to a free spare, allocating only when both are busy. Texture
  maxima fell to 0.45/0.47ms. The stress fixture completed 63 updates and 63 uploads with one new image. Kept in
  `7c9cef0f1`.

## Profiling notes

- `zox_tst_profile_frame` provides per-system maximum and average deltas; `ZOX_SAMPLE=<absolute path>` samples the main
  thread and `ZOX_SAMPLE_ALL=1` includes workers. Use an absolute path because tests run from the binary directory.
- A system's Vulkan time may include the frame's first fence wait. Split image creation, staging, command recording,
  garbage collection and pool resets before attributing it to uploads. One measured 9.99ms wait contained 9.96ms of
  actual fence time.
- `ZOX_PROFILE_TABLES=1` enables Flecs table-creation diagnostics in a debug build. The near-4 trace showed new tables
  from combinations of build, dirty, disabled and generation tags, with no single redundant table to remove. Don't
  redesign those states without a measured proposal.
- `perf_terrain` counts material and mesh child traversals, excluding its terrain-busy scan. One near-4 run measured
  3,131,284 material calls and 170,345 mesh calls. These counts motivate investigation, but don't by themselves justify
  a cache or prove frame cost.
- At near 4/far 32, streaming averaged 11.73ms: 8.00ms systems, 3.12ms merges and 0.61ms remaining, while idle stayed
  2.49ms. A repeat counted 574 adds, 363.5 removes, 160.2 sets and 11 deletes per frame across 10 merges. These are
  mostly streamed entity creation and work-state transitions; avoid a state redesign without a lifecycle/pooling plan.
- At near 6, systems accounted for about 7.98ms and merges 2.51ms of an 11.17ms average frame. GPU fences were large
  occasional outliers, not the main steady cost. Terrain CPU grid/light work and structural ECS churn remain the main
  targets.
- Flecs' merge timer includes its observer notifications. The profiler no longer subtracts observers twice and reports
  commands, merge calls, observer calls and new tables per frame. Near 4 measured 9.86ms wall: 6.81ms systems, 2.40ms
  merges and 0.65ms remaining, with 898 commands and 12 merge calls. Near 6 measured 10.59ms wall: 7.56ms systems,
  2.37ms merges and 0.66ms remaining, with 881 commands and 12 merge calls.
- The existing unload lifecycle already reuses a whole column when a streamer returns before its bounded deletion.
  There is no smaller safe pooling change in that path: chunks are children of the terrain rather than the column, and
  departure must unlink lateral neighbours, rebuild surviving border meshes, remove `ChunkLinks` entries and release
  mesh/fence resources. Retaining departed chunks instead would need explicit memory bounds, cleanup and stale-work
  invalidation, plus idle and re-entry benchmarks. Don't add a persistent chunk pool without that measured proposal.
