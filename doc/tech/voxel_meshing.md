# Voxel Meshing

How terrain and voxel models become renderable faces, which approaches came before, and the invariants that must not be
lost during a fix or optimization. This is a performance-sensitive path: **do not replace its architecture without an
agreed plan, exact geometry tests, visual checks, and before/after performance measurements**. Extra CPU/GPU traffic is
not justified by correctness alone; a proposed overhead must be measured and approved.

## Code map

- Terrain CPU meshing: `src/chunks/chunks3/sys/build_grid.c`, called by `sys/build_textured.c`.
- Terrain CPU relighting: `src/lights/lights3/sys/build_smooth.c`; it must visit faces in the mesher's order.
- Shared terrain GPU grid: `src/lights/lights3/fun/smooth_grid.c` (`smooth_grid_fill`, `smooth_grid_borders`). Its
  post-fetch neighbour-light check leaves the mesh queued when lighting is still settling instead of baking that grid.
- Terrain GPU pipeline: `src/lights/lights3/sys/gpu_mesh.c`.
- Compute shader and GPU buffers: `src/chunks/chunks3/fun/gpu_mesh.c` (`GpuMesher`, `gpu_mesh_grid`).
- Colored model CPU meshing: `src/chunks/chunks3/sys/build_colored.c`.
- Colored model GPU meshing and greedy merging: `src/chunks/chunks3/sys/vox_gpu.c`, `fun/greedy.c`.
- Shared face corners, winding and material hiding: `voxel_face_vertices_n`, `voxel_face_indicies_n`,
  `block_material_hides`.

The voxel octrees are authoritative. A voxel grid or mesh is temporary derived data; raycasts and physics continue to
read the octrees.

## Previous approaches

### Recursive `SidesOctree` terrain meshing

Until 2026-11-25, each terrain material built a second octree describing its visible sides. The mesher recursively
walked that tree with the voxel tree and emitted a quad for each visible node face. Smooth lighting walked the same
sides. This supported coarse nodes and mixed neighbour LODs, but required another component, locks, build triggers and
`BuildChunkSides` synchronization. Side construction was roughly 80–90% of CPU terrain meshing cost.

The voxel-grid replacement was first built as an experiment and compared against this path. On 2026-11-25, debug
`perf_terrain` at far 8 improved load settling from 11.12s to 6.82s and stream steps from 8.64s to 7.02s. The old path
was then removed in commit `0c06d7a73` (`SidesOctree removed`). Restoring it would be an architectural change, not a
small regression fix, and would need new measurements.

### Flattened octrees on the GPU

The first GPU mesher flattened an octree and walked the flattened representation in the compute shader. It had no
neighbour-chunk data and paid repeated tree-navigation costs. On 2026-11-20 it was replaced by the padded byte grid
already used for smooth lighting. A 32³ terrain chunk's grid is about 39KB per tree. This substantially reduced GPU
meshing time and naturally added neighbour access.

### Current CPU voxel grid

Commit `c902f486f` (`terrain meshed from a voxel grid`) made CPU terrain use the GPU mesher's face rule directly,
without building `SidesOctree`. The grid is filled for each mesh build and released with the system run; it is not a
second persistent world representation.

Colored models retain their own optimized walk. Up to depth 7, a pyramid of node pointers makes neighbour reads cheap;
deeper models use octree reads. A later greedy pass merges compatible model faces. Terrain does not currently use that
greedy pass because repeating atlas UVs and the separate smooth-lighting pass need explicit handling.

## Terrain face algorithm

### Grid layout

At render depth `d`, `size = 2^d` and `length = size + 2`. The chunk occupies coordinates `0 .. size - 1`; one cell of
border surrounds it. The byte index is:

```c
((x + 1) * length + (y + 1)) * length + (z + 1)
```

Directions are left, right, down, up, back, front. CPU terrain needs the six face neighbours. Smooth lighting and GPU
meshing fill all 26 neighbours because corner lighting and ambient occlusion also read edges and corners.

### Neighbour LOD states

Each face neighbour is sampled at the depth it actually draws, not merely the depth of its stored tree:

- **Same depth:** copy its touching voxel layer.
- **Coarser:** replicate its coarse node value over the finer grid cells it covers. Detail that the neighbour does not
  draw must not hide a face.
- **Finer:** sample the finer neighbour's touching layer at its drawn depth. Closed nodes are uniform.
  For an open node, the touching children determine exactly which parts of the coarse face show.
- **Open / unsettled** (`chunk_side_open`, 255): treat the border as air during generation or an LOD swap. Neighbours
  rebuild after it settles. This avoids holes but can expose temporary internal faces; see the unresolved transition
  edge case below.
- **Missing:** no loaded voxel tree. Terrain draws only the top face into a missing chunk; other edge faces are culled.

An open octree node's own value may be stale or air even when every fine child along the touched face is solid. Never
skip fine reads just because the initially filled coarse border byte is zero. Commit `0c06d7a73` fixed this in
`voxel_grid_fill`, but GPU-side `smooth_grid_borders` retained the old zero-byte early-out. On 2026-12-01 the same rule
was applied there without changing the grid or upload layout. `gpu_lod_borders` checks both the filled bytes and actual
compute output: the old early-out emits 10 faces instead of 6, including four internal +x faces.

### Materials and visibility

For voxel value `v`, `drawn[v]` says whether this material's mesh emits it and `hides[v]` says whether it hides this
material's faces. Air neither draws nor hides. Solids hide every material; liquids hide their own material but not a
solid behind them; block-vox entries do not emit cube terrain faces.

A drawn voxel emits direction `n` when its adjacent cell does not hide it, subject to the missing/open rules above.
Back-face culling is a separate rendering stage: disabling it cannot repair an internally emitted quad. Conversely,
correct geometry must retain the established corner order and six indices.

### Partial coarse faces

A single byte can answer "is any part of this coarse face exposed?" but cannot describe which fine subcells are
exposed. Drawing one whole coarse quad whenever any fine subcell is air covers solid subcells with internal geometry.
This is specifically the low-detail-mesh to high-detail-neighbour direction. A high-detail mesh beside a low-detail
neighbour copies that neighbour's large voxel across its border cells and needs no subface split. Count-only tests miss
the problem: one air subcell and one correctly subdivided face both produce one quad.

Both meshers use `fun/border.c` to sample the touching layer while the neighbour is locked.
Uniform cells use the ordinary padded grid. A direction that contains a partial cell adds a temporary
byte plane grouped by coarse cell. A zero tile means a whole face follows the normal grid rule.
Samples in a partial tile distinguish hidden and exposed subcells. Only exposed subcells emit geometry.
CPU relighting visits the same tiles in mesh order. UVs and corner lights are interpolated over the original face.

GPU terrain uploads a 28-byte header plus one byte per fine side cell for affected directions,
in the existing voxel buffer and dispatch. At neighbour depth 5 one plane costs 1,024 bytes.
The CPU pre-count includes each exposed subface before allocating output buffers.
See [the regression fixtures](../mistakes.md).

### Water and output order

Lowered liquid tops use the block's height in eighths. A hidden side beside lower liquid of the same material emits a
step from the neighbour's top to this block's top. Uniform faces retain their original whole-quad behavior.

CPU smooth lighting historically matches vertices by face order. If subdivision, merging or reordering changes the
mesh, relighting must change with it; otherwise colors attach to the wrong vertices. Four vertices per face and their
corner order also matter to model skeleton-weight generation.

## GPU pipeline and performance constraints

1. Worker threads fill `GridVoxels`, `GridLights` and 27-bit presence masks under the relevant octree locks.
2. `MeshDirty` moves the filled grids to the main thread. Uploads and dispatches have a small per-frame budget.
3. One compute invocation handles one voxel. It tests the six neighbours and atomically claims a face slot, writing four
   vertices, six indices, UVs and corner lights.
4. The indirect draw command holds the emitted index count. Terrain draws directly from GPU buffers; no mesh readback
   occurs in normal rendering.
5. `faces_wanted` is read after a fence. If output room was too small, buffers grow and the mesh is dispatched again.
   Visible and first-reveal terrain meshes pre-count on the CPU. Hidden prepared revisions can use their existing room;
   a fence-pending target is not ready, and any overflow grows and redispatches it before publication.

Do not add synchronous GPU reads to gameplay. `zox_gpu_storage_read` waits and is for tests/counters. Be equally careful
with extra storage-buffer bytes, extra dispatches and duplicate fine-voxel scans: they affect mobile bandwidth and
streaming latency even when a desktop screenshot looks correct.

## Regression tests: required layers

Fast, minimal tests should prove geometry as data before launching a streamed world:

- `chunk_sides`: exact visible directions and counts for isolated, adjacent and sealed voxels; all six directions;
  same, finer and coarser neighbour LODs; deterministic seeded patches; independent direct-voxel oracles.
  `chunk_lod_toggle_side` is the direct regression for the unresolved swap case: a solid LOD-toggle neighbour should
  hide its border, while a generating neighbour must stay open. The old rule fails the first assertion with 64 faces.
  `chunk_lod_commit_oracle` checks old/prepared/first-reveal borders and the centre-only/early-rebuild antitheses at
  depth pairs 3→4, 4→5 and 0→5; it is a data-level acceptance oracle, not proof that the ECS transition is atomic.
  `chunk_mesh_commit` verifies the actual ECS active/preparing commit for two materials and drives the real transition's
  same-LOD prepared-target selection for a neighbour revision. `chunk_lod_mesh_plan` and `gpu_mesh_plan` verify the
  optional six-depth plan on CPU and GPU grid filling against the unplanned open-border antithesis.
- `chunk_lod_faces`: exact partial-face corners, not just a count; all six directions, an asymmetric opening, and depth
  pairs 3→4, 4→5 and 0→5.
- `gpu_lod_borders` and `gpu_lod_depths`: read back actual compute meshes, checking the grid bytes, total and internal
  face counts, and each opening's offset and width, including depth 4→5 and 0→5.
- `stream_seams`: deterministic manually placed chunks and LOD transitions, checking settled borders against direct
  voxel reads. The streaming machinery should not be the only face-rule test.
- `stream_seams_world`: procedural movement/soak coverage after the minimal cases pass.
- `chunk_mesh_faces`: a deterministic 27-chunk fixture builds the centre before generating its right-hand neighbours. It
  proves the centre first has exposed faces, then checks every drawn face on all axes after those neighbours arrive. CPU
  and `--gpu_meshing` runs both pass seven checks with zero internal faces.
- `terrain_faces`: manually run `bash bsh/game_tests/run.sh terrain_faces` to audit every shown mesh in valid chunks four
  chunk cells around the real player. Its oracle uses `get_block_materials` and `block_material_hides`: non-cube models,
  liquids and missing chunks are not solids. The host run checked 315 chunks and 24,273 faces with zero internal faces;
  physical-device checks remain separate.
- `terrain_meshing_view`: wait for settled meshes, four live viewport textures and an actual draw; reject a blank image.
  Inspect the resulting image with an image tool. `terrain_meshing_underside` adds two low free-roam views, and
  `terrain_meshing_depth5` repeats them with 32³ terrain chunks; run these on debug and release, on the real GPU too.
- `chunk_mesh_flicker`: audit loading and continuous movement, using the voxel snapshot behind each drawn mesh. Missing
  cells and stable excess faces are separate assertions; pending builds, uploads, fences and LOD transitions are not
  stable geometry.
- `terrain_playtest`: audit every drawn underside frame for 120 frames, including transient unneeded faces. With seed
  `531765983`, one reproduced run produced 36,575 unneeded faces over 15 frames and a dark internal-face grid;
  sampling only four frames missed it. The same seed with `--gpu_meshing` now passes ten checks with zero unneeded
  faces over all 120 frames. Streaming can select a different spawn on another run, so the direct fixture is the
  deterministic guard. `underside_stale.ppm` captures the first bad frame on a failure.

For this class of bug, verify CPU/GPU meshing × OpenGL/Vulkan. Android Vulkan requires an on-device visual check. Also
capture a real fixed-seed, no-UI game view and compare it with the geometry test. A test's screenshot must not be all
black, captured before terrain settles, or accepted solely because a file exists.

Useful antitheses: force all six faces visible on adjacent cubes (10 visible faces must become 12), remove one expected
border, or restore the stale-zero early-out. A test that cannot fail under its targeted mutation is not proving the
rule.

## Android bugs

**Xiaomi 14, Vulkan GPU meshing (2026-12-02).** Opposite terrain faces were reported on the phone. An x86_64 Android Vulkan probe in Waydroid on Radeon 780M (RADV) passed **384/384** visibility checks: all 64 solid/air neighbour patterns in all six directions. The probe used the engine’s interior `face_shows` logic with fixed uniforms and host-compiled SPIR-V. The full mesh emitter, Android runtime shader compilation and Xiaomi Adreno driver remain unverified.

**Follow-up (2026-12-05):** corrupted terrain still occurred on the phone. Host Vulkan tests passed directly and with `ZOX_VK_STAGING=1`, and Android SwiftShader passed `render_smoke`, `terrain_smoke` and the 9,318-face `terrain_gpu_mesh` oracle. A Vulkan copy barrier omitted indirect-command reads; it now includes them. The phone confirmed that this correction did **not** fix the corruption.

The phone also confirmed that only opaque terrain was affected; water remained correct and used the CPU mesher at that time. The regression window included commit `8ddf5c732`, which added block lighting as a second `R32_UINT` vertex attribute sharing the sky-light buffer at a four-byte offset. The compute UV oracle still passes, so the UVs are not missing from the mesh data. Packing the adjacent sky/block words into one `R32G32_UINT` / `uvec2` simplified the draw interface, and host Vulkan/OpenGL UV, geometry, lighting and terrain checks passed, but the Xiaomi 14 confirmed that this **did not fix the corruption** either. Do not treat either the barrier or attribute packing as the established root cause.

A full Android `perf_terrain` run in a hardware x86_64 emulator on the Radeon 780M (RADV) then passed and its captured terrain was clean. The `zox_gpu_uv_debug` raw-UV diagnostic also rendered cleanly there. A normal textured rebuild passed `perf_terrain`, `terrain_meshing_underside` and `stream_seams` on RADV, and `terrain_meshing_view` on SwiftShader. These results do not reproduce the Xiaomi/Adreno corruption; the ARM64 diagnostic APK is for comparing the phone's actual vertex UV input against that clean reference.

On the connected Xiaomi 14 (Adreno 750), `terrain_gpu_mesh` initially passed with 9,319 faces while the plain
no-skybox/no-post `terrain_smoke` capture had zero non-background pixels. Zero Vulkan workers and direct indexed draws
did not change it, ruling out secondary command recording and indirect-command reads. A one-voxel oracle then found the
actual failure: the shader's debug channel calculated all four corners correctly, and every packed `w` survived, but the
vertex buffer held zero `xyz` for corners 1–3. A compute-to-compute copy saw the same zeros, ruling out stale CPU
readback. The reduced four-corner writer passed; buffer qualifiers, expression rewrites and loop-comparison changes did
not.

The common emitter's direction/subface/corner nesting triggered the bad Adreno position stores. `emit_vertex` now owns
one corner's UVs, height, packed metadata and stores, and the face calls it explicitly for corners 0, 1, 2 and 3. This
removes the innermost dynamic loop without splitting or disabling the meshing algorithm. This is platform-independent:
there is no device or backend conditional; all OpenGL and Vulkan compute meshing uses the same `emit_vertex` source.
The permanent `gpu_mesh_minimal` and `gpu_liquid_minimal` oracles assert exact positions (including full/half liquid
heights and whole-texture UVs), while `gpu_mesh` checks every face's corners and indices against the CPU reference at
all depths. `gpu_lod_borders`, `gpu_lod_depths`, `terrain_gpu_mesh`, `terrain_smoke`, `liquid_smoke` and
`liquids_smoke` cover the LOD, streaming and rendered paths. These are registered regular tests, not one-off phone probes. The Xiaomi failure was
deterministic, so these oracles catch the old shader there; another driver can correctly compile the old pattern and pass.
Host/emulator passes alone therefore cannot prove an Adreno-specific codegen regression is absent—run the affected
physical device after changing this emitter. On the phone, `gpu_mesh_minimal`, `gpu_lod_borders`, `terrain_gpu_mesh` (18 active meshes, 9,319 faces) and `terrain_smoke` (424,002
drawn pixels, 187,523 in the centre) pass. Normal `perf_terrain` also passes with all 35 shown meshes on the GPU; its
opaque terrain is visibly intact. Host Vulkan passes the minimal oracle, 86 full mesh/reference checks, 13 UV checks,
both LOD suites, `terrain_gpu_mesh`, `terrain_smoke` and `perf_terrain`.

The large cyan water wall was a separate renderer bug, also reported on the Retroid Pocket Mini. The four-chunk
`liquids_smoke` fixture reproduced it on host Vulkan and OpenGL, so it is not Adreno-specific. The GPU water buffers,
indices, transforms and shader uniforms were all correct; skipping `chunk_gpu_transparent_render_system` did not remove
the plane. The actual source was `chunk3_transparent_render_system`: unlike the opaque CPU renderer, it lacked a
`!GpuMesh` exclusion and drew compute buffers through the CPU textured shader with the wrong vertex/light layout. Adding
that exclusion reduced the fixture from 92,370 covered pixels to 938, matching its CPU control (943). The bounded-coverage
oracle fails the old giant plane and passes on host Vulkan GPU, OpenGL GPU and CPU paths. Phone confirmation is pending
the nightly build. `gpu_liquid_minimal` also passes all 18 full/half-height, whole-texture and split-light checks there.

Separately, out-of-frame compute dispatch now waits for the frame before allocating its descriptor set, so a later upload
wait cannot reset the pool still used by that dispatch. The minimal compute write/read probe passes on host and phone.

## Edge cases

### Low-detail mesh beside a high-detail neighbour

The bug occurs when the mesh draws at a lower resolution than its neighbour. One border cell of the
mesh corresponds to several detailed neighbour voxels. The current grid reduces all of them to one byte: if any detailed
voxel is air, the shader emits the whole large face, including portions backed by solid detailed voxels. This creates
internal geometry between chunks even though the total quad count can look correct.

The opposite direction does not need subdivision: a large neighbour voxel is copied across the higher-detail mesh's
border cells. Missing and unsettled neighbours are separate states, described above, and must not be conflated with
partial coverage.

Reduced `VoxelNode`s normally retain a representative solid value at an open parent (`optimize_reduce_octree_node`
chooses the child mode, skipping air), and uniformly solid branches collapse. A fully solid detailed border should
therefore already read solid at the higher node; tests must distinguish that case from a genuinely mixed parent. A mixed
parent's representative value still cannot describe which detailed children are solid, which is the partial-face issue.
The stale-zero defensive test is separate and must not be presented as proof of the main Android failure.

The strict `stream_seams` oracle checks every fine border cell and rejects these hidden portions. `chunk_lod_faces`
provides the minimal geometry case. A solution must preserve both checks on CPU and GPU.

The earlier dense mask prototype would have added 196,608 bytes at depth 5 even on uniform meshes.
The current side planes are temporary and allocated per direction only when partial coverage is found.

### Transient internal faces during LOD swaps

`chunk_side_depth` treats an unsettled neighbour as air. This prevents holes when its LOD changes, but a visible old or
new mesh can draw solid border faces behind that neighbour until the post-swap rebuild. These are visible as a dark
internal-face grid from underneath the terrain. Settled-only tests and `extra_stable` do not catch them; use
`extra_unneeded` on every drawn frame. `chunk_lod_toggle_side` keeps that unplanned rule as an intentional antithesis
and fails with 64 faces; `chunk_lod_mesh_plan` is the production-style planned control and passes.

Two attempted shortcuts were rejected by tests. Sampling target depth for every mesh removed the underside excess but
caused 557 missing seam cells in `chunk_mesh_flicker`. Limiting that rule to replacements with pairwise readiness
removed the GPU failures in one run but left 5,014 CPU missing cells because a neighbour could be blocked by a third
chunk. A connected-group barrier then held initial terrain loading open, and excluding first meshes caused stable
excess faces. The section below explains the resulting ECS scheduler and the additional lifecycle failures it had to
solve before becoming accurate in playtests.

### Atomic border revisions: how the current scheduler works

The invariant is: **the two sides of every visible chunk border must describe the same drawn world in every frame**. A mesh
built against air shows internal faces when its neighbour is actually solid. A mesh built against a future LOD can leave
holes while its neighbour still draws the old LOD. Publishing one side before the other is therefore not enough; the
centre and its affected borders become visible together in one deferred ECS merge.

This changes transition scheduling, not the voxel octrees, padded grids, partial-face subdivision, GPU buffers, shaders or
back-face culling.

#### A two-chunk example

Suppose chunk A changes from depth 4 to 3 and neighbour B remains at depth 4:

1. A keeps drawing its active depth-4 mesh. B keeps drawing its active depth-4 mesh too.
2. A gets a hidden depth-3 `PreparingMesh`. B gets a **different hidden depth-4** `PreparingMesh`; rebuilding B's enabled
   mesh in place would expose the future border before A changed.
3. A's prepared border reads B at planned depth 3. B's prepared border reads A at planned depth 3. Other neighbours use
   their current active depth, not a pending `RenderDepth`.
4. CPU and GPU workers build, light and upload the hidden meshes. The old active set remains visible and unchanged.
5. Once every required mesh is ready and all revisions still match, one ECS commit enables both prepared meshes and
   disables both old meshes. `ActiveDepth` and `ChunkDrawRevision` change with that commit.

The same-LOD replacement for B is the important detail. An LOD swap is not only a change of resolution; it is also a
border-content change on all six face neighbours.

#### What the ECS data means

- `ActiveMesh`: the mesh currently presented for one chunk material.
- `PreparingMesh`: the hidden replacement being built for that material. It may have the same `RenderDepth` as the active
  mesh because the border, not the LOD, changed.
- `RenderDepth`: a requested or mesh-specific LOD, not proof of what is currently drawn.
- `ActiveDepth`: the last committed chunk depth. New chunks initialize it to `chunk_side_open`, avoiding material scans
  before their first reveal. Synthetic or older entities without it fall back to reading active links.
- `MeshBorderDepths`: six bytes on a prepared mesh, one planned depth per face neighbour. CPU grid filling and GPU grid
  filling read this same plan. `chunk_side_open` means no visible neighbour exists yet.
- `ChunkDrawRevision`: increments when the active mesh set actually changes, not when an unchanged mesh is shown again.
- `MeshBorderRevisions`: the six neighbour revisions captured with a prepared plan. A mismatch rejects the stale build.
- `MeshGroupOwner`: the root whose plan is using this prepared mesh. A preceding owner keeps its lease instead of another
  root overwriting the plan and causing a rebuild loop.

A group is at most the changing root and its six face neighbours. The root changes depth; each neighbour replaces only
its touching border at its committed active depth. `chunk_transition_priority` spreads ownership spatially so adjacent
roots do not all wait for the lowest entity ID. Scheduling state is ECS data, not a static array of recent swaps.

#### Preparation, readiness and publication

`chunk_mesh_group_collect` gathers the root and active neighbours. `chunk_mesh_prepare` selects or creates the hidden
meshes, reusing disabled cached meshes for same-LOD revisions, and attaches their plans and `BuildMesh`. A preparation
never publishes in the same call: deferred `BuildMesh` must become visible first, or an older `MeshBuilt` could publish
stale geometry.

`chunk_mesh_group_ready` then requires every changed mesh to be planned, built, lit, uploaded, with no pending GPU fence and
revision-current, with no unfinished generation. Targets with unfinished build/upload tags skip full plan matching until
that work completes; final publication still performs every readiness and revision check. `chunk_mesh_group_commit`
performs the visibility changes together in a deferred ECS merge. The queue, transition and hold systems run on the main
thread in `zoxp_cameras`, after transforms and before rendering, reusing the existing render merge rather than adding
sync points between layout and IK workers. It remains single-threaded because it can spawn prepared meshes and must not
mutate an immediate Flecs table while that table is locked.

A first reveal has no `ActiveDepth`, so it is open to its neighbours while unseen. Its first mesh and any active
neighbours' border revisions still publish together. `chunk_first_group` checks that adjacent first meshes do not become
one world-sized loading barrier and that a first reveal beside active terrain forms only the necessary group.

#### Why earlier attempts failed

- **Open while any LOD was dirty:** avoided holes temporarily, but showed solid internal faces between chunks. That was
  the underground grid and flicker.
- **Sample target depth for every mesh:** removed those excess faces but caused 557 missing seam cells because visible
  neighbours still drew the old LOD.
- **Use target depth only for replacements with pairwise readiness:** left 5,014 CPU missing cells. A neighbour could be
  held by a third chunk, so pairwise readiness was not a complete dependency check.
- **One connected-group barrier:** held initial terrain loading open. Excluding first meshes instead left stable excess
  faces. First visibility must participate without turning the whole world into one group.
- **Global gather tables and immediate mutation:** per-table iterators are not a world snapshot, global `ct_*` state was
  unsafe, and immediate writes can hit Flecs' locked-table assertion. The current pass uses ECS components and a
  single-threaded deferred commit.
- **Competing roots rebuilding one neighbour:** groups overwrote each other's plans and repeatedly dispatched the same
  mesh. `MeshGroupOwner` now gives the preceding transition a preparation lease.
- **Committing immediately after preparation:** an old `MeshBuilt` survived the deferred `BuildMesh` tag and allowed stale
  geometry to publish. Preparation therefore returns before the readiness/commit frame.

`chunk_lod_toggle_side` retains the unplanned open-border rule as an intentional antithesis: it still emits 64 internal
faces. `chunk_lod_mesh_plan` proves the planned rule culls them while preserving open generation. `chunk_mesh_commit`
checks 25 ECS invariants, including same-LOD ping-pong, stale-plan rejection and no revision churn. `stream_seams`
checks all 11 stages and 573 settled borders. These data checks are required alongside visual playtests.

#### Performance work still in progress

The correctness work is not a licence for unlimited duplicate work. Prepared meshes, border builds, uploads and queue
waiting must be measured. Temporary logging and the static commit-position cache were removed. `ActiveDepth` now caches
one part of the active state in ECS, while larger pending-entry and per-frame budget work must also remain ECS-driven.

The target is **3 ms worst transition-scheduler frame and stable 144 fps**, so the complete frame must remain below **6.94 ms**.
Two 3ms-budget runs both peaked at 2.9ms, meeting the scheduler requirement while mean settle stayed at 3.302/3.246s.
Worst whole frames were 23.29/21.38ms, so stable 144fps is still unmet, but the non-atomic spike gap is much smaller.
The current control measured 18.41ms worst whole frame and 3.0ms worst transition. Atomic's 10.24ms mean frame is
slightly better than the control's 10.52ms, but its 3.246s settle remains about twice 1.611s. The next comparison is
therefore duplicate work: 237,734 versus 134,821 `BuildMesh` additions and 198,128 versus 126,432 `MeshDirty` additions.

The LOD-invariant border optimization addresses that duplication directly. A neighbour revision is skipped only when
every touching voxel value is identical at the old and new LODs; first reveals and changed fine detail still prepare a
revision. `chunk_lod_invariant` checks all six directions, coarsening and the first-reveal exclusion. The two runs cut
`BuildMesh` from 237,734 to 138,678/138,729 (within about 3% of the control's 134,821), and settle from 3.246s to
1.776/1.785s (within about 11% of the control's 1.611s). Transition peaks are 2.1/2.3ms. Their 24.06/24.28ms worst
whole frames show that a separate outlier remains outside the transition budget.

A profile of the same workload found `app_gpu_end_system` at 55.1ms, `region_towns_system` at 16.3ms and
`chunk_gpu_mesh_system` at 9.0ms. The non-atomic profile found the same classes at 57.5ms, 15.9ms and 10.0ms. These
shared driver, region and mesh-upload outliers are not an atomic regression. Profiling perturbs frame timing, so use the
unprofiled runs for comparisons and the profile only to attribute costs.

After the invariant optimization, `stream_seams` passed all 71 checks on Vulkan GPU, Vulkan CPU, OpenGL GPU and
OpenGL CPU meshing. The focused invariant fixture passed 14 checks. These cover the CPU/GPU and backend matrix without
claiming Android on-device verification. Every optimization
must preserve the geometry tests above and be compared with the same seed, build and backend.

Pre-transition baseline, one release Vulkan `perf_meshing` run with seed 666 on 2026-12-02: terrain grid totals at
16³/8³/4³ were 0.1002/0.0211/0.0032ms; full-detail-neighbour `grid*` at 8³/4³ was 0.0295/0.0155ms, and the far-16
world mix was 60.12ms. Its direct-voxel oracle confirmed all seven terrain counts, including the subdivided 222 and 235
faces. These are single-run meshing numbers, not streaming results; compare repeated runs on the same machine.

Matching release Vulkan `perf_terrain` baselines, seed 666, far 8, real GPU, one CPU and two GPU runs on 2026-12-02:

- GPU meshing: load 0.556/0.552s; six stream steps averaged 0.880/0.971s (slowest 1.435/1.463s); streaming
  128.3/122.7 average fps, 38.0/34.4 1% low, 64/68 frames over 11.1ms. `chunk_gpu_grid_system` averaged
  0.46/0.48ms and `chunk_gpu_mesh_system` 1.61/1.63ms. The stream added 39,229/39,137 `BuildMesh` and
  36,899/36,772 `MeshDirty` tags.
- CPU meshing: load 0.613s; steps averaged 1.445s (1.317–1.606s); streaming 124.6 average fps, 46.6 1% low,
  99 frames over 11.1ms. `chunk_textured_build_system` averaged 0.91ms and `build_smooth_lights_system` 1.09ms.
  The stream added 54,083 `BuildMesh`, 48,382 `BuildMeshColors` and 47,167 `MeshDirty` tags.

All three runs passed. Their current `tst/perf_terrain/perf_terrain.ppm` captures were inspected and showed equivalent
non-blank terrain views. The work-tag counts are the baseline for judging duplicate border builds; these few runs are
not evidence of a speed difference or regression.

This design trades transient mesh memory and duplicate border builds for correctness. Before implementation, measure
and review prepared-mesh counts, extra CPU/GPU builds, bytes uploaded, dispatch counts, group sizes and wait frames.
Fixed-seed debug/release `perf_meshing` and `perf_terrain` runs must show that the cost is bounded; correctness alone
does not approve the extra work.

## Change protocol

See [performance experiments](experiments.md) for accepted and rejected optimizations, their measurements and the
benchmark protocol.

1. Reproduce the visible problem and identify the smallest incorrect mesh as data.
2. Add a focused deterministic test and demonstrate the antithesis fails.
3. Prefer the smallest correction in the existing path. Do not change grid formats, component layouts, dispatch counts
   or CPU/GPU responsibilities as part of an unplanned bug fix.
4. Run the exact geometry tests, streaming tests and all four backend/meshing combinations; inspect real captures.
5. Run `perf_meshing` and relevant `perf_terrain`/streaming measurements before and after. Compare on the same machine
   and build type, with fixed seeds and multiple rounds. Record bytes uploaded, dispatch counts and output face counts
   when the data path changes.
6. Update this document and the related plan/results pages. Commit only the scoped, verified change.

Historical measurements are baselines, not permission to skip new measurements. In particular, `doc/results.md` records
CPU grid meshing's 2026-11-25 improvements and `doc/plans/gpu_meshing.md` records GPU grid sizes, timing and draw costs.

For the minimal GPU stale-border fix on 2026-12-01, release `perf_terrain` at far 8 with GPU meshing measured old versus
fixed stream-step averages of 0.566s versus 0.568s and 0.572s (two fixed runs). `chunk_gpu_grid_system` averaged 0.33ms
in all three runs. This supports no measurable streaming regression, not a claimed speedup. These historical timings predate partial-face subdivision.

## End-user streaming benchmark at render distance 24

On 2026-12-02, `perf_terrain` ran four times on the AMD Radeon 780M (RADV Phoenix) with the same release binary, Vulkan GPU meshing, world seed 666, far distance 24 and vertical distance 3. Each process loaded a fresh world and made six stream moves. Rows follow execution order.

| Atomic transitions | Initial load (s) | Mean settle per move (s) | Median streaming frame (ms) | Mean frame (ms) | P99 frame (ms) | Mean transition system per frame (ms) |
|---|---:|---:|---:|---:|---:|---:|
| Off | 4.075 | 1.572 | 11.33 | 10.55 | 16.58 | 1.65 |
| On | 27.298 | 7.275 | 6.14 | 6.89 | 17.21 | 1.63 |
| On | 27.426 | 7.338 | 6.29 | 7.01 | 17.18 | 1.71 |
| On, cleaned ECS path | 8.063 | 3.433 | 16.18 | 14.91 | 27.73 | 4.73 |
| On, `ActiveDepth` | 7.784 | 3.207 | 13.33 | 12.14 | 22.41 | 2.70 |
| On, `ActiveDepth` repeat | 8.199 | 3.191 | 13.67 | 12.48 | 22.80 | 2.87 |
| On, cached readiness check | 7.727 | 3.148 | 13.80 | 12.59 | 22.10 | 2.78 |
| On, ownership precheck | 7.434 | 3.148 | 13.64 | 12.62 | 22.53 | 2.86 |
| On, 3ms transition budget | 10.265 | 3.302 | 11.59 | 10.27 | 18.55 | 1.66 |
| On, 3ms transition budget repeat | 10.164 | 3.246 | 11.68 | 10.24 | 18.49 | 1.64 |
| On, invariant borders | 10.197 | 1.776 | 11.02 | 9.92 | 17.30 | 0.78 |
| On, invariant borders repeat | 10.339 | 1.785 | 11.21 | 9.95 | 17.77 | 0.84 |
| Off, current control | 4.061 | 1.611 | 11.45 | 10.52 | 16.17 | 1.58 |
| Off | 4.138 | 1.633 | 11.55 | 10.49 | 17.51 | 1.71 |
| On, distance and age queue | 8.511 | 1.898 | 11.42 | 10.47 | 18.42 | 1.37 |
| Off, same queue control | 4.078 | 1.580 | 11.31 | 10.54 | 15.92 | 1.66 |
| On, owner-filtered queue | 7.965 | 1.854 | 11.34 | 10.26 | 18.27 | 1.21 |
| On, owner-filtered repeat | 8.032 | 1.860 | 11.45 | 10.35 | 18.34 | 1.20 |
| On, single ownership gate | 7.751 | 1.859 | 11.40 | 10.43 | 17.92 | 1.18 |
| On, single gate repeat | 7.787 | 1.863 | 11.34 | 10.28 | 18.22 | 1.16 |

Making the queue the sole ownership gate removed two duplicate group-owner computations per owner root. The repeat runs
settled in 1.859/1.863s with 1.18/1.16ms average transition time and 20.31/20.25ms worst streaming frames. Settle is
unchanged within run variation; the lower scheduler average and initial load are the gains.

Aggregate counters found 890,967 root calls before owner filtering, of which 678,716 (76%) were non-owners. Filtering
those entries while filling the terrain queue reduced roots to 218,719/219,088 and transition averages to 1.21/1.20ms.
The two runs settled in 1.854/1.860s with 142,922/142,776 `BuildMesh` additions. Streaming worst frames were 18.93ms
and 22.69ms; the repeat's outlier contained an 8.0ms texture upload, not transition work. Initial-load worst frames of
30.76/35.79ms remain a separate concern. This improves the prioritized queue but does not claim stable 144fps.

The distance-and-age queue restored near-camera priority. Against the two invariant-border runs, initial load improved
from 10.197/10.339s to 8.511s and worst streaming frame from 24.06/24.28ms to 20.05ms; mean settle increased from
1.776/1.785s to 1.898s. The transition system averaged 1.37ms and peaked at 3.0ms, with 144,536 `BuildMesh` additions.
The non-atomic control remained near its previous results. This is an initial-loading improvement, not yet a settle-time
improvement; the extra group rechecks and builds remain optimization work.

The cleaned run removed temporary transition logging and the static commit-position cache, but predates the
`ActiveDepth` cache. Its worst streaming frame was 30.56ms and the transition system peaked at 14.2ms. The two
`ActiveDepth` runs reduced transition peaks to 8.8/9.1ms and worst whole frames to 24.07/24.63ms; the cached readiness
check measured 8.1ms and 23.25ms. The 3ms average scheduler target is now met in all three cache runs, but stable
144fps is not. Peak scheduling, GPU meshing and terrain catch-up still need independent measurement.

Terrain took longer to become ready with atomic transitions enabled. The workload spanned more frames, which lowered the typical cost per frame. Frame timings exclude the benchmark's terrain-busy scan. Load and settle times include that scan and measure elapsed time until terrain is ready. This benchmark measures timing. The seam tests check geometry.

To reproduce, set `zox_tst_atomic_transitions` to `0` or `1` and use a separate output directory for each run. After the first build, add `--nobuild` to reuse the same binary.

```bash
zox_tst_seed=666 zox_tst_timeout=650 zox_tst_atomic_transitions=0 zox_tst_dir=tst/far24_off \
    bash bsh/tst.sh perf_terrain --release --gpu --stress --far 24 --vertical 3 --vulkan --gpu_meshing
```

### Proposal to reduce frame spikes and terrain catch-up time on all platforms

At far 24, the worst streaming frame was 48.52 and 52.48 ms in the two atomic runs, versus 18.86 and 19.31 ms with atomic transitions off. The transition system itself peaked at 18.4 and 20.8 ms with atomic on. These peaks warrant profiling even though the median frame improved. The logs do not establish that the system peak and whole-frame peak occurred together.

1. **Trace one slow frame and one slow move.** Count roots examined, groups prepared, meshes rebuilt, plans discarded, groups waiting for lighting or upload, and groups committed. Record scheduler CPU time and queue age alongside the frame number. Compare the worst frames with ordinary frames and identify which waits occupy the six stream moves. Aggregate counters in memory to keep logging out of the timed path.
2. **Avoid repeated preparation.** If the trace shows repeated checks on unchanged groups, keep one pending entry per root and revisit it when a required border, mesh, light or upload changes. Coalesce repeated edits and LOD requests. Revalidate the root, neighbours and their revisions before publishing. Test unloads and rapid LOD reversals so an obsolete completion cannot reveal an old mesh.
3. **Bound the work that runs in one frame.** Separate preparation from the final group swap. Process ready groups before starting more builds, carry unfinished preparation into the next frame, and use measured elapsed time to limit new work. Prioritize visible nearby changes and track queue age so distant chunks still finish. Keep the complete border swap indivisible. Tune the budget against both frame spikes and settle time because a smaller budget alone can prolong catch-up.
4. **Check each change independently.** Repeat the far-24 release benchmark with the same seed, six moves and GPU settings. Record load time, settle time per move, P99 and worst frame time, and the number and longest streak of frames exceeding the display interval. First beat the atomic baseline on both settle time and worst frames, then work toward **3ms worst transition-scheduler frame and stable 144fps (6.94ms per complete frame)**. The earlier roughly 1.6s-per-move and 19ms figures are intermediate comparisons, not the final target. Apply the same measures on each supported platform against its own baseline. Run CPU and GPU seam checks and inspect borders during swaps, including first reveal, unload and reversal.

## Rejected shortcuts

- Disabling GPU meshing globally to hide a GPU correctness bug.
- Changing OpenGL/Vulkan back-face culling to compensate for internally generated faces.
- Accepting matching aggregate face counts as proof of correct geometry.
- Using the mesher's own assumptions as the only test oracle.
- Relying on screenshots without exact data assertions, or on a screenshot that may be blank or unsettled.
- Adding GPU mask/upload bandwidth without an approved design and performance evidence.
- Broadly reverting to `SidesOctree` without treating that as a measured architectural decision.
