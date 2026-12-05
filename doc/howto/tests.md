# Fast Tests

How to make an automated test small and fast, so it catches an edge case every run without costing the suite.
Writing tests in general, tst.sh and every test by area: [engine/tests.md](../engine/tests.md). What a test can start
with and what each costs: [onboarding.md](../onboarding.md) (Small and fast).

## Test the function, set its data by hand

When a bug lives in one function, call that function on data you build yourself, not through a world that has to get
there on its own.

- **The example: `tst dark_last_step`** ([src/lights/tst/dark_last_step.c](../../src/lights/tst/dark_last_step.c)).
  The bug: a dark reaching a voxel on its last step darkened it without looking round it, so a glow stone beside it
  never relit (a home stayed dark once its door shut).
  - Through the game (`home_door_glow`): a town, its homes, every door opened and shut. It took ~30s and failed ~1 run
    in 3, depending on the path the dark took.
  - Through one chunk (an air chunk, a sealed room, a glow stone in its roof): 20-27s, almost all of it the chunk's
    sunlight being taken out of the room. It still didn't hit the case: the dark rarely reaches that voxel on its
    last step.
  - Set by hand: a light octree of depth 2, a glow stone's voxel, the air under it darkened as a dark's start does,
    then `dark_flood_light` with its distance spent. One frame, the same every run, and it fails on the old code.
- **Build only what the function reads.** `dark_flood_light` takes octrees, queues, a solidity and a glow table: an
  octree set with `set_VoxelNode` / `set_LightOctree`, queues made with `i_LightQueue`, tables as plain arrays. Pass
  NULL for what it handles missing (neighbour chunks, actives).
- **Use a geometry primitive for a platform material smoke.** `render_smoke` spawns one red cube, not terrain data:
  it covers the mesh upload, material shader and camera output, then requires red pixels in the centre screenshot.
  Terrain generation, block lighting and chunk meshes belong in their own tests. `render_smoke`, `terrain_smoke`,
  `liquid_smoke` and `liquids_smoke` set `--noskybox` and `--nopost` in their own setup on every platform, so screenshots contain only the
  fixture and its clear colour. A noisy skybox can accept a blank mesh; tests of those effects must keep them enabled.
- **Put the case in directly**, the input that's rare in play: a distance of 0, a voxel at a chunk's edge, an empty
  queue, a value at its limit. Don't wait for the world to make it.
- **Check what the function does**, not what the world shows later: here, the light it queues back. The world turning
  that into light and a mesh is checked by other tests.
- **Prove it with the bug back**: put the old code back, see it fail (this one: no light queued), then restore.

## When a world is needed

- The least it needs: a void, an air chunk, the menus' camera ([onboarding.md](../onboarding.md), Small and fast).
- **Wait on what you check**, not everything settling: one voxel's light, not the whole chunk's. Waiting for a chunk's
  sunlight to settle was most of `glow_views`' and `door_glow`'s time.
- **Wait for the whole state the assertions need.** `player_spawn` waits for `Grounded == ground_state_grounded`, air at
  the character's origin and solid ground within four blocks below. Its old three-second settling delay could end on the
  frame terrain or collision changed, sampling the origin inside its supporting block; none of those assertions is relaxed.
- **No second edit on one voxel in a frame**: two edits queued for one voxel, the second one wins. A room's walls laid
  over its glow stone's spot left bricks there; its light at placement still lit the room once, so the test looked right
  and checked nothing.
- **Read mesh faces with the shared helper**: `zox_tst_chunk_mesh_faces` and `zox_tst_mesh_faces`
  (`src/terrains/voxel/tst/light_helpers.c`) read actual CPU vertices/colors or GPU buffers, with corners and sky/block
  light in the same form. Upload can leave zero-length CPU arrays or remove those components; that is not a blank mesh or
  a light flash. Include `light_helpers.c` before the test that uses them rather than adding another mesh traversal.
  For hidden-face oracles, use `get_block_materials` and `block_material_hides` for the drawn mesh's material. A nonzero
  voxel is not necessarily a hiding solid: models and other materials differ, and `terrain_voxel_at` returns `-1` for a
  missing chunk.
- **Trim unused chunk layers**: the chunk-parent fixture defaults to 27 chunks (`zox_tst_chunks_y_min = -1`,
  `zox_tst_chunks_y_max = 1`). Set both bounds before the fixture spawns: `0` and `1` builds the middle and top 18;
  `0` and `0` builds only the middle 9. The top and bottom bounds get their sky and beam caps.
- **Remap coordinates when lowering depth**: a chunk's side is `1 << depth`, and its y layer is `floor(y / side)`.
  Lowering depth can halve meshing work, but only after moving the fixture's blocks into existing chunks and proving
  the same checks and antithesis. Exact LOD lighting is not interchangeable at different depths; keep the original
  depth when the sampled light is the point of the test.

## Reports and isolated runs

- Run `bash bsh/tests/core.sh` on Linux to compile Core with Flecs alone and run every test Core registers.
- Run `bash bsh/tests/all.sh` to verify the game across the same eight native test shards as CI. The runner builds once and launches all eight in parallel. Each shard gets a share of the host's CPU cores, one software rendering thread, its own fixture directory and eight network ports.
  Follow the first shard with `tail -f tst/shard_1/run.log`. Results go to `tst/results_1.tsv` through `tst/results_8.tsv`. The runner waits for every shard and returns nonzero if any failed.
  Use `bash bsh/tests/all.sh --nobuild` to repeat a run against the same binary. CI checks platform builds separately. To include that check locally, also run `bash bsh/tst.sh lint_builds`.
- **Build and test in separate targets when runs overlap**: `zox_tst_dir=<name>` writes logs under `tst/<name>/` and the executable under `bin/tst_<name>/`. Two runners must not use the same output target.
- **Regenerate the full report with `bash bsh/tests/report.sh`**. It reads `tst/results.tsv` and replaces `doc/tests.md` with the run's summary, duration bands, failures and per-test timings. Optional arguments are a different TSV and output path: `bash bsh/tests/report.sh tst/results.tsv tst/report_preview.md`.
- The usual complete sequence is `bash bsh/tst.sh all`, then `bash bsh/tests/report.sh`. The report script returns nonzero when the run had failures.

## Tools, not tests

A test playing the whole game (towns, homes, a player walking) is slow and depends on what the world made. Keep it as
a tool to check by hand, out of `bash bsh/tst.sh all` (`zox_tst_set_game("test_name")`), with a minimal test for the
case it found: `home_door_glow` is the tool, `dark_last_step` the test. `bash bsh/tst.sh screenshot` is also a tool:
it captures the player's view to `tst/screenshot.ppm` (add `--xr-sim` for two eyes), but has no visual regression check,
so it stays out of the full suite.
