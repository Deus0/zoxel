# Chunks Module

The chunks module owns voxel data, spatial chunk relationships, level-of-detail selection and mesh construction. It does
not own terrain streaming, block lighting or GPU resource management itself; those modules consume the chunk data and
mesh requests described here.

Detailed references:

- [Chunks3: Voxel Meshes](chunks3.md): textured and colored mesh support, materials, ambient occlusion and greedy meshing.
- [Voxel Meshing](voxel_meshing.md): the face algorithm, neighbour-LOD rules, historical approaches and invariants.
- [Octrees](octrees.md): the authoritative voxel representation.
- [Lighting](lighting.md): sunlight, block light, flooding and smooth vertex lighting.
- [States and Change Events](states.md): tags versus byte states and their costs.
- [Engine performance experiments](experiments.md): accepted and rejected optimization measurements.

## Code map

| Area | Location | Responsibility |
|---|---|---|
| Shared components | `src/chunks/com` | `Chunk`, `GenerateChunk`, `GenerateModel`, `NodeDepth`, `FindNeighbors` |
| Two-dimensional chunks | `src/chunks/chunks2` | `Chunk2`, integer position/size and four neighbours |
| Three-dimensional chunks | `src/chunks/chunks3` | Voxel octrees, six-neighbour links, materials, LODs and meshes |
| Terrain streaming | `src/terrains/voxel` | Tunks/columns, spawn queues, distance and LOD requests, bounded unloading |
| Terrain generation | `src/terrains`, `src/heights`, `src/biomes` | Fills the authoritative voxel octrees |
| Lighting | `src/lights/lights3` | Light octrees, smooth grids, CPU vertex colours and terrain GPU meshing |
| Rendering | `src/rendering` | CPU/GPU mesh resources, upload state and draw data |

`src/chunks/chunks3/_.c` imports components, systems, prefabs, IO, networking and tests. `init_side_child_indices` builds
the shared child-order table used when reading the four children on one side of an octree node.

## Core data

- `ChunkPosition` and `ChunkSize` locate the chunk in chunk coordinates. `NodeDepth` describes its voxel octree;
  `RenderDepth` is the requested drawing depth and may be lower than `NodeDepth`.
- `VoxelNode` is authoritative. Meshes, padded voxel grids and side samples are temporary derived data. Physics,
  raycasts and edits continue to read the octree rather than a mesh.
- `ChunkNeighbors` stores the six face neighbours. `ChunkLinks` on a parent maps integer chunk positions to entities.
  Diagonal neighbours are gathered only when a 27-chunk grid needs them for corner lighting or GPU meshing.
- `RenderDistance` controls the requested LOD. `ActiveDepth` records the depth currently shown, including
  `chunk_side_open` when nothing is shown and `chunk_side_mixed` when materials disagree.
- `ChunkDrawRevision` changes when the shown mesh set changes. Border plans use it to reject work built against an old
  neighbour revision.
- `GenerateChunk` and `ChunkLodDirty` are byte states for multi-step generation and LOD transitions. `BuildMesh`,
  `BuildMeshColors` and `MeshDirty` are work tags on meshes, not permanent chunk properties.

Do not add a second persistent full-resolution representation merely to simplify a border fix. A proposed cache or
larger upload layout needs memory bounds, invalidation rules and before/after measurements.

## Entity hierarchy and ownership

For textured terrain, the usual hierarchy is:

```text
terrain
└── chunk                         voxel data, neighbours, requested/active depths
    └── chunk material            solid, water or another block material
        ├── active mesh           currently drawn LOD revision
        └── preparing mesh        hidden replacement being generated/uploaded
```

`ActiveMesh` and `PreparingMesh` are links on the material. A material can retain disabled mesh revisions so returning
to a recent LOD does not always require another entity. Only enabled meshes draw; the active link alone is not the
renderer visibility rule.

Terrain also has tunk entities. A tunk is a vertical column with a `Chunk3Stack`; it owns streaming state rather than
its chunks. `TunkLinks` maps column positions to tunks. Regions persist once created because generated features can
cross column boundaries.

## Build pipeline

1. Streaming requests a column or changes its `RenderDistance` and `RenderDepth`.
2. Generation updates `VoxelNode`; neighbour links and lighting are refreshed around it.
3. `BuildMesh` requests geometry. CPU meshing fills a temporary padded grid and emits quads. GPU meshing fills a shared
   grid on workers, uploads it and dispatches the compute mesher on the main thread.
4. CPU smooth lighting writes four corner colours per face in exactly the mesher's face order. GPU terrain meshing
   writes vertex light data with geometry.
5. Upload/fence and lighting state must settle before a replacement is ready. `MeshBuilt`, `MeshColorsBuilt`,
   `MeshFence`, `BuildMesh`, `MeshDirty` and `MeshColorsDirty` are readiness inputs, not interchangeable flags.
6. The transition publishes a ready revision. A visible edit can update an active mesh; an LOD replacement remains
   hidden until its atomic group commits.

See [Voxel Meshing](voxel_meshing.md) before changing face visibility, coarse/fine border sampling, winding or partial
faces. Disabling render back-face culling is not a meshing fix.

## Atomic LOD transitions

Atomic mode is enabled by `zox_chunks3_atomic_transitions`; `transition_legacy.c` retains the per-material fallback.
The current path is split across:

- `sys/transition_queue.c`: gathers toggle-ready roots, orders them by distance plus queue age, and selects one owner
  for adjacent changing chunks.
- `sys/transition.c`: collects a group of up to seven chunks, plans six border depths/revisions per mesh, prepares
  hidden replacements, waits for group-wide readiness and commits the enabled mesh set together.
- `sys/transition_shared.c`: shared busy/readiness helpers, draw revisions and mesh activation.

A prepared mesh's `MeshBorderDepths` records the neighbour depths it must be built against. `MeshBorderRevisions`
records the corresponding draw revisions. Matching plans during preparation and validating revisions before commit
are both necessary: a group can change while one of its targets is still building. Do not skip repeated plan matching
merely because the group is already waiting; that experiment produced moving LOD seams and was reverted.

Queue, transition and hold systems run in the camera phase after transforms and before rendering. Grid preparation is
worker work; GPU upload/dispatch is main-thread work. Preserve normal Flecs deferred mutation and avoid adding sync
points to repair ordering symptoms.

### Border invariants

- The old active mesh remains drawable while its hidden replacement builds.
- Every chunk in a changing border group must be ready before any member publishes its replacement.
- Outside neighbours use their active depth, not an unfinished `RenderDepth` target.
- Unsettled or generating neighbours are open to face building; loaded neighbours at another LOD are sampled at the
  depth they actually draw.
- Final publication rechecks readiness, lighting, pending fences/uploads and border revisions.

## Streaming lifecycle

A streamer crossing a column boundary populates `TerrainSpawnQueue`. Distance-only updates are cheap and separated from
spawn/LOD work; the remaining queue uses a per-frame time budget and aging. Close-to-camera work must retain priority
when changing this queue.

Departing columns receive `TunkUnloading`. Returning before deletion reuses the same column and removes the tag.
Otherwise `tunk_unload_system` deletes at most `zox_stream_unload_chunks` chunks per frame, allowing one final stack to
cross the bound. Unloading unlinks surviving neighbours and requests border rebuilds before deleting the chunk.

A persistent departed-chunk pool is not a local optimization: it would need bounded memory, neighbour invalidation,
stale mesh/fence cleanup and idle/re-entry benchmarks. See `experiments.md`.

## Spatial occupants

`ChunkEntities` tracks entities currently inside a chunk for LOD updates. `ChunkLink` is a weak back-link, so unloading
terrain must not delete an entity merely because it walked into that chunk. NPCs have separate spawn ownership through
`ChunkCharacters`; their home chunk controls their lifetime. Block-vox entities similarly have explicit owner links.

Keep ownership links distinct from spatial membership when changing unloading, deserialization or network replication.

## Validation

Fast data fixtures should cover exact face counts and border values before long visual tests. For a transition or
meshing change, run at least:

```bash
bash bsh/tst.sh chunk_mesh_commit --release
bash bsh/tst.sh chunk_first_group --release
bash bsh/tst.sh chunk_transition_queue --release
bash bsh/tst.sh terrain_gpu_mesh --release --vulkan --gpu_meshing
bash bsh/tst.sh stream_seams --release --vulkan --gpu_meshing
bash bsh/tst.sh stream_seams --release --vulkan
bash bsh/tst.sh stream_seams --release --opengl --gpu_meshing
bash bsh/tst.sh stream_seams --release --opengl
bash bsh/tst.sh chunk_mesh_flicker --release --vulkan --gpu_meshing
bash bsh/tst.sh lod_light_flash --release --vulkan --gpu_meshing
```

Static seam fixtures do not cover every moving-stream ordering. `chunk_mesh_flicker` moves through terrain and checks
blank/partial meshes, missing and excess border faces, LOD boundaries and light flashes. Inspect real captures for
visual changes; data-only success is not visual approval.

### Unresolved moving transition edge case

The seed-666 moving fixture has intermittently exposed a transient seam with one active mesh rebuilding at a new depth
beside a neighbour still showing its old depth. The unchanged control reproduced the same eight-cell seam, so this is
not attributable to the lighting-cache experiment that helped reveal it.

A same-LOD root beside a changing neighbour needs a dedicated regression fixture. Two attempted changes were not
accepted: including every changing neighbour with its pending target, and additionally holding active meshes until all
neighbour swaps settled. Both increased moving-test seam failures. Future work must account for active in-place border
rebuilds as well as hidden atomic replacements, and must pass repeated moving runs rather than only static groups.

The seam diagnostics now print active/preparing links, `MeshGroupOwner`, border depths and revisions. A reproduction
showed one visible active mesh still owned by a neighbouring group and the two sides rebuilding with asymmetric stored
plans (depth 3 on one side, 4 on the other). Four further local fixes were rejected after moving tests: ignoring plans
on unowned active meshes produced 1,700 internal faces; extending holds alone left a seam; forcing every prepared
target disabled produced 1,667 missing cells; and immediate scalar ownership writes with a same-pass committed guard
produced 1,530 missing cells. The next fix must trace the activation and
ownership lifecycle as a whole rather than change one of these guards independently.

## Performance measurements

Use release, seed 666, Vulkan GPU meshing and the real GPU. Player-quality comparisons use near 4–6 and vertical 3;
record average frame, P99, worst frame, idle and settle time. Do not trade lower detail or slower loading for a frame
time claim.

Current near-4/far-16 reference (2026-12-03): streaming averaged **7.96ms / 125.6 FPS**, with **18.52ms P99**, a
**19.82ms worst frame** and **0.923s average settle**. Systems accounted for 5.49ms, Flecs merges 2.00ms and other work
0.50ms. Idle averaged 1.38ms.

Near-4/far-24 and far-32 references and rejected experiments are recorded in [experiments.md](experiments.md). Profile
before choosing the next target; transition, grid preparation, GPU submission, light flooding and structural merges all
contribute to worst frames.
