# Mistakes to avoid

## Restored GPU buffers are not ready to draw, 2026-12-05

A valid GPU link is not proof that its resource is initialized. Android intermittently crashed in `glDrawElements` after restoration, while lifecycle tracing showed the same render texture later initialize correctly and draw. Dirty-skip guards only hid the ordering problem and broke ordinary canvas buttons. Two guards nevertheless survived the first cleanup in `basic3_render_system` and `render_uis`; they could hide pending status-bar updates and were removed without restoring the workaround.

The reproduced root gap was restoration enabling draws after allocating buffers but before uploading their data. The fix is upload-published `MeshRenderCount`: elements start at zero, disposal resets them to zero, and the basic3 and 2D uploaders set their index count only after writing the buffers. Renderers respect zero without consulting `MeshDirty`; ordinary edits retain the old count while their update uploads. The local hardware Android emulator reproduced the null-pointer crash and then passed both smokes and minimize/restore with the same process id. Trace the complete render-texture lifecycle and preserve the existing initialization pipeline rather than adding speculative draw guards. Keep the desktop `gpu_restore` and `gpu_restore_game` image/count antitheses alongside the Android lifecycle test.

## Android paths need core pathing and terminated strings, 2026-12-05

Test captures initially used the desktop-relative `../../tst`, then an unterminated Android `data_path` produced garbage in the path. Platform tests must use the core pathing layer's writable data directory, not a hardcoded desktop path or a direct platform API in the test. Android pathing now uses `zox_copy_string`, which includes the null terminator; `clone_str` does not.

## Chunk-local positions depend on depth, 2026-12-05

Lowering `terrain_depth` without moving fixture coordinates is not a valid optimization. A chunk's side is `1 << depth`, so a floor at `y = 4` belongs to layer 0 at depth 3, not to the layer-1-only fixture. The first depth-3 floor test therefore queued its floor into nonexistent chunks and drew nothing. Moving it to `y = 12` reached the chunks, but the two-depths-coarser floor then measured much darker than full detail, so it was not the same lighting fixture. Recompute chunk and local coordinates for the new depth, and keep the original depth when exact LOD sampling is part of the assertion. Use a lower depth only after proving the smaller fixture preserves the regression checks and antithesis.

## Test counters must identify their subject, 2026-12-04

`punch_wind_up` counted every melee hit in the world, so an NPC fighting nearby could fail the player's single-hit check. Count hits through the character's `PlayerLink`, not a global total alone. Timing assertions must also use the scenario's units: the hit is allowed two frames, so `2 * zox_delta_time` is meaningful at CI frame rates while a fixed 0.1 seconds is not.

## Cleanup must stay centralized, 2026-12-04

While investigating a healed block's missing mesh, an explicit mesh invalidation was added to `remove_block_health`. That contradicts the cleanup design: callers should only destroy the entity, while the `VoxelDrawn` removal observer handles remeshing. Do not patch individual callers with knowledge of rendering cleanup. Fix the observer, its parent lookup, or its scheduling so a plain destroy works for every path.

## Concurrent test builds replace the shared binary, 2026-12-04

Running a focused build while `bsh/tst.sh all` was still running replaced the binary used by later tests in the full suite. Those tests failed with `nice: './zoxel-dev.bin': No such file or directory`, so the run was invalid and had to be restarted. The process mistake was running concurrent tests without separate output targets; the build defect should have been raised with the architect immediately rather than worked around silently. Use `zox_tst_dir=<name>` for independent logs and binaries, and stage final builds to a temporary file in the target directory followed by an atomic rename rather than deleting the target folder.

## Mixed-LOD chunk borders, 2026-12-01

A reduced octree parent can hold a solid voxel value while one or more of its children on the touching face are air. Both terrain meshers used that parent to cull a coarse face beside a finer chunk. A single fine air cell in a 2×2 patch then produced zero vertices where a quad covering one quarter of the coarse face was needed. Emitting the whole coarse quad covers the other three cells with internal geometry.

The chunk tests repeated the mesher's assumption. One expected zero faces, and the stream audit sampled the finer neighbour at the coarse mesh's depth. This let missing geometry pass. Derive expected visibility from each neighbour's drawn depth and material, then compare it to the positions and directions of the emitted faces. Check missing and excess coverage separately. A passing stale-parent test with a uniformly solid touching layer exercises a different case.

Reproduce with the following commands from the repository root.

```sh
bash bsh/tst.sh chunk_sides
bash bsh/tst.sh chunk_lod_faces --nobuild
bash bsh/tst.sh gpu_lod_borders --nobuild
bash bsh/tst.sh stream_seams --nobuild --cpu_meshing
bash bsh/tst.sh stream_seams --nobuild --gpu_meshing
```

The corrected chunk fixture exposed omissions in all six directions. In the OpenGL software-rendered streaming fixture, 1,726 fine border-cell observations lacked coverage across 573 settled border comparisons. The count accumulates across stages and can include the same location more than once.

## Terrain playtest startup

The terrain camera playtest was registered with the menu-only flag and waited for a character that could never spawn. Use normal game startup for this scenario. Inspect fresh surface, roaming and underside captures and use the same world seed when comparing meshers. A saved screenshot alone only establishes that a frame was captured.
