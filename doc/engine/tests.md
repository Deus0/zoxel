# Tests

Zoxel tests run the real game: a test boots it, waits for the world to be ready, checks it, and exits.

```bash
bash bsh/tst.sh list                     # every test
bash bsh/tests/core.sh                   # build and run only Core and Flecs (Linux)
bash bsh/tst.sh player_spawn             # build debug, run one
bash bsh/tst.sh all                      # run every test (before every commit)
bash bsh/tests/all.sh                    # run the eight native CI shards locally, in parallel
bash bsh/tst.sh stream_npcs --repeat 5   # intermittent bugs
bash bsh/tst.sh <name> --gdb             # a backtrace on a crash
bash bsh/tst.sh <name> --nobuild         # rerun without building
bash bsh/tst.sh vulkan_clear --vulkan    # the vulkan build (bin/tst_vulkan), on lavapipe, --release: bin/tst_release_vulkan
```

- `zox_tst_dir=<dir>`: tst.sh writes logs and test files there instead of `tst/`, and builds to `bin/tst_<dir>/`
  instead of `bin/zoxel_*_dev/` (`zox_tst_out=<name>` names that build), i.e. to keep two runs in one checkout from
  rebuilding each other's binary.

- Exit code 0 is a pass. A failed run's log is kept: `tst/<name>_failed_*.log`.
- `bash bsh/tst.sh all --shard 2/8` runs the second of eight even parts (by the times in [tests.md](../tests.md)),
  `--skip <name>` leaves one out. `all` writes each result to `tst/results.tsv`: name, seconds, PASSED or FAILED,
  and why a failure failed (its timeout or stall, else its first error, else how it was killed).
- `bash bsh/tst.sh lint_builds` checks compilation and linking. On Windows it checks OpenGL and Vulkan.
  On Linux it checks headless, OpenGL, and Vulkan for each available Linux architecture, plus Windows
  through MinGW when installed. The Linux runner reports when Vulkan headers are missing.
- `bash bsh/build.sh zoxel --check --vulkan --out lint_local` uses the release defines with optimization
  and link-time optimization disabled. It links an executable without staging runtime files.
- Tests run hidden (`--background`), silent, with software rendering, capped memory and a timeout.
- tst.sh builds `--debug --logs`. Testing a `--profiler` build with `--nobuild` adds merges (pipeline_syncs fails on it)
- Tests run on `--tiny` terrain, ones in `medium_tests` (bsh/tst.sh) on `--medium` (far lods to compare), ones in
  The on-demand [town screenshots](tools.md#town-screenshots) use far and tall terrain (--vertical 8),
  little fog, 1080p, and seed 375758414. The [particle GIF](tools.md#particle-gif) shares the
  capture settings and defaults to tiny terrain. Both captures are excluded from `tst.sh all`.
- Tests render in software (mesa llvmpipe, offscreen). The egl device is picked by machine: 0 on x86, 2 on the
  arm board. Override it with `zox_tst_egl_device=<n>` ("Invalid EGL device is requested" means a wrong one).
- Tests use their own settings (defaults, i.e. Block Res 4). To run like real play, copy real ones in:
  `zox_tst_settings=$HOME/.config/zoxel/settings.cfg bash bsh/tst.sh clothes` (a finer Block Res doubles every model).
  Load tests also take `zox_tst_save=<realm folder>`, a copy of a real save.
- Web tests (`bash bsh/web_tst.sh [names]`, [DevOps](devops.md)) run in headless chromium, swiftshader's webgl, with
  `--tst-timescale 2`. `zox_web_tst_cpu=<n>` slows the page's cpu n times, as ci or a slow machine:
  `zox_web_tst_cpu=8 bash bsh/web_tst.sh --nobuild player_spawn` (8 is slower than ci). `zox_web_tst_args` and
  `zox_web_tst_timeout` (180s) change the game's args and the browser's limit.
- Android tests (`bash bsh/android/tst.sh`, [Android](android.md#smoke-tests)) run the native `render_smoke` and
  `terrain_smoke` on an adb device, then minimize and restore the app. CI uses an x86_64 emulator; Waydroid and phones
  work locally.
- `make run` is the release build, tests the dev one: a release-only bug needs the release binary (`make prerelease`).
- The harness is [src/_/tst/_.c](../../src/_/tst/_.c), the runner [bsh/tst.sh](../../bsh/tst.sh).

## Writing one

A test is two functions in a module's `tst/` folder, registered in the module's import:

```c
// tst: my_thing, what it checks, in a line or a few
//  - run: bash bsh/tst.sh my_thing
byte zox_tst_my_thing_ready(ecs* world) {
    // called every frame: return 1 once the world is ready to check
    zox_tst_waiting = "the player's character";     // logged if it times out
    return zox_valid(dbg_player);
}

void zox_tst_my_thing_check(ecs* world) {
    zox_tst_check(1 + 1 == 2, "maths broke, got [%i]", 1 + 1);
}

void zox_tsts_my_module() {
    zox_tst_add("my_thing", zox_tst_my_thing_ready, zox_tst_my_thing_check, 30);
}
```

- **In game by default**: tests start with `--autostart`, straight into a new game.
- **Menus**: `zox_tst_set_setup(name, NULL, 1)` runs through the main menu instead (no game).
  Pure logic tests (composing, octrees, mixing) use it too, they're quicker.
- **The void**: `zox_tst_set_setup(name, zox_tst_void_setup, 1)`: the player's character alone, no game or terrain
  (src/controllers/tst/void_player.c). From the main menu a realm of its own (its body parts and items) and the
  player's character far past the menu's scene, kept there by its tags (`DisableGravity`, no `InsideBlock` or
  raycast), its camera on its head in first person, the player set playing; `zox_tst_player_spawn_ready` and
  `zox_tst_player_character` work as in a game. For tests of the body, its poses and what it holds, isolated from
  streaming and physics, and without the terrain's wait: `held_view` `guard_pitch` `free_roam_pose`
  (more to move: todo.md, Tests).
- **Exits**: `zox_tst_set_exits(name)` passes when the app closes itself (exit buttons).
- **Two processes**: a test in tst.sh's `paired_tests` runs with `<name>_client` beside it, a second game with its own
  log (`tst/<name>_client.log`); both must pass, and `all` doesn't run the client alone. They meet on a net port of
  their own (`--net-port`, `zox_tst_net_port`, 23460), not a game hosting on the machine. `network_pair`: one hosts in
  a game, the other joins from the menus, each sees the other's body move.

## Patterns

- **Stages**: a test that does several things keeps a stage and its frames, one step per stage
  (`tst resume_no_punch`, `tst quest_dialogue`). Wait a few frames after a change: commands are deferred.
- **Deterministic**: if what you need is random (a quest giver nearby), make it, don't wait for it
  (`tst quest_dialogue` makes an npc a quest giver).
- **The fake mouse**: [src/ui/tst/helpers.c](../../src/ui/tst/helpers.c), `zox_tst_mouse(position, pressed)`,
  `zox_tst_find_click`, `zox_tst_ui_pointer_position`. Press and release on different frames.
- **The fake keyboard**: tests read no real keyboard (`zox_keyboard_fake`, on for every `--tst`), so a key a test
  sets on the player's `Keyboard` stays held until it lets go: `zox_set(keyboard, Keyboard, { .w.is_pressed = 1 })`
  walks a character like a player (`tst zeland_walk`). Before, SDL overwrote it each frame and tests pushed velocity.
- **Listening**: tests run silent. A test can turn sounds on (`nosounds = 0`) to check sounds spawn, nothing
  plays. To hear one: `--sounds`, to record one: `SDL_AUDIO_DRIVER=disk` (see [audio.md](../tech/audio.md)).
- **Files to look at**: write a `.wav` or a screenshot with `zox_tst_path("song.wav")`: it goes in the test's own
  folder, `tst/<test>/song.wav`, unless the name has one (`zox_tst_path("models/cokie.ppm")`), making the folders;
  never a hardcoded path: the game runs from `bin/<build>/`, tst.sh passes the folder. A screenshot is a `.ppm`
  (tests read it back) with a `.png` beside it to open (graphics/fun/screenshot.c, _/io/fun/png.c).
- **A screenshot of a game**: `bash bsh/tst.sh screenshot` (`tst/screenshot.ppm`), `--xr-sim` for the XR simulator's
  two eyes side by side (a 1440x720 window, each eye square). This is a manual capture tool, not a visual regression
  test, so `bash bsh/tst.sh all` leaves it out.
- **Looking at a held block in first person**: `bash bsh/tst.sh held_view`, then `tst/held_view/` (down, level,
  up): a plain block held, in the void, checked in view, on the palm's side of the hand, clear of the view's middle
  and upright (src/actions/tst/held_view.c).
- **Looking at a character**: `bash bsh/body.sh` (your settings, i.e. Block Res 5), then `tst/body_views/body_views.png`: a
  dressed character in the void from 4 viewports (src/equipment/tst/body_views.c).
- **Looking at an animation**: `zox_gif_record(path, fps)` records the screen from the next frame, `zox_gif_stop()`
  finishes it (src/graphics/fun/gif.c, each frame its own 256 colours, held for the real time between frames). i.e.
  `bash bsh/punch.sh`: the punch from 4 angles, `tst/punch_views/punch.gif`, `punch_slow.gif` (2s) and
  `tst/punch_views.png` (its frames in a grid); `zox_tst_gif_fps=30` for more frames (20 by default).
  `bash bsh/walk.sh`: the walk from 4 angles, `tst/walk_views/walk.gif`, crouched `crouch.gif`, and `tst/walk_views.png`.
  `--bones` on any of these draws the bones over the body made see through and painted by bone.
- **Looking at a model**: `bash bsh/model.sh <name>` (iterating a blueprint: edit, run, look at
  `tst/models/<name>.png`, ~45s with the build, ~10s `--nobuild`), or `zox_tst_model=<name> bash bsh/tst.sh model_views`, then `tst/model_views.ppm` (kept per model in `tst/models/<name>.ppm`): a realm
  model from 4 viewports on gray (`spawn_viewport_camera`, `CameraFilter`, see [src/models/tst/model_views.c](../../src/models/tst/model_views.c)).
  `zox_tst_model_variants=1` shows a model group's first 4 variants side by side instead (i.e. `zox_tst_model=chook`).

- **Chunk lighting**: [src/terrains/voxel/tst/light_helpers.c](../../src/terrains/voxel/tst/light_helpers.c), with the
  room helpers in glow_relight.c: a block's light by channel (`zox_tst_light_at`), a hollow box written as an edit or
  as generation writes (`zox_tst_box_write`), its walls' and inside's light (`zox_tst_box_lights`), a chunk's light
  stage (`zox_tst_chunk_light_stage`), each drawn face with its corner lights, gpu or cpu (`zox_tst_chunk_mesh_faces`),
  and the most light a face may have (`zox_tst_face_light_bound`). Start from the air chunk fixture (air_chunk.c), as
  tst generated_dark does.

## Game tests

A game test plays the game as a player would: a whole game, input, a flow through several modules (right click an
npc, talk it through). They're slow and broad, so they're kept out of `bash bsh/tst.sh all` and pre release runs:

- `zox_tst_set_game(name)` after `zox_tst_add` makes one; it's listed as `[tst] game: <name>`, not `[tst] test:`
- non-gameplay tests suppress the app's start-scene vox before boot, so it cannot contaminate visual comparisons; game
  tests and ordinary startup keep it. The decision uses stable test metadata, not the transient test-name string
- `bash bsh/game_tests/run.sh` runs them all, `run.sh list` lists them, `run.sh <name> [tst.sh options]` runs one
- the logic under each keeps its own small tests in the regular suite (a game test finds a bug, a small test pins it)
- examples: `npc_talk` and the procedural `stream_seams_world` soak; the broader `lakes`, `home_glow`,
  `town_furniture`, `menu_flow`, `npcs_after_load`, `navigator_inventory`, `coop_navigator` and
  `coop_respawn_navigator` scenarios; `run.sh list` is the current list

## When you fix a bug

Add a test that would have caught it, small: when the bug is in one function, call it on data set by hand
([howto/tests.md](../howto/tests.md)). Then **check it does**: put the bug back, run the test, see it fail.
(`tst node_graphs` fails with the old exclusive `NodeLink`.)

## The tests

| Area | Tests |
|---|---|
| Lints (scripts, no game) | `lint_systems`: system names, signatures, timers (bsh/lint_systems.sh) |
| Core | `hashmaps` `arrayd` `arrayd_moves` `queue_moves` (allocated components through ecs table moves) `links_api` `links_cleanup` `flecs_wildcard_remove` (a flecs bug worked round, fails once flecs fixes it) `children` `node_graphs` `spawn_queue` |
| Maths | `maths_vectors` `maths_quaternions` |
| Physics | `physics_steps` `physics2_motion` `physics2_rotation` `physics3_motion` `physics3_rotation` `physics3_gravity` `physics3_rolling_gravity` `terrain_collisions` `terrain_ledges` (each also `_10fps` `_30fps`), gravity turned: `terrain_collisions_up` `_x` `_z` `terrain_ledges_x`, see [physics.md](../tech/physics.md) |
| Octrees and chunks | `octree_*` `chunk_positions` `chunk_io` `block_table` `block_table_remap` `chunk_sides` `vox_mesh_grid` `pipeline_syncs` `tilemap` |
| Block damage | `block_break_damage` (manual health and lethal cleanup) `block_break_dispatch` (two manual chunks, both seam directions, interior and corner edits, first gpu dispatch) `block_break_streaming` (direct neighbour unload/return around an edit) `block_break_streaming_world` (the procedural 64-break loop, a game test) `block_health` `block_crack_textured` `block_break_player` |
| Furniture | `furniture_place` `furniture_fillers` `furniture_rotation` `block_vox_hits` `block_data_queue` `block_datas_io` `doors` (open, close, swing, pass through, saved) `door_save` (a shut room in the void, saved and loaded, dark) `door_glow` (a glow stone at the far end of a shut hall in the void, past the sun's reach: the door opened lets the sun in, shut the glow alone lights it) `block_activate` (a right click uses a block) `bed_sleep` |
| Terrain | `biome_heights` `biome_map` `region_place` `region_place_prior` `region_zones` `town_homes` `home_roofs` `town_maps` `town_maps_empty` `vegetation_trees` `vegetation_cover` `vegetation_chunks` `vegetation_across` `oil_flow` (oil a liquid of its own) |
| Textures | `texture_noise` `texture_outline` `texture_crack` `texture_water` `texture_graybox` `texture_voronoi` `texture_bmp` |
| Lights | `glow_light` (a fixed-seed manual chunk fixture: a sealed tunnel dark before its glow stone, light falling off beside it, dark after removal, every sample settled) `smooth_lights` `lod_lights` `lod_chunk_lights` `block_vox_lights` `block_vox_light_sampling` `glow_relight` (a covered hole, a loaded chunk: glow stones light again) `door_light` (light through a door only open) `door_sky` (a door's light kept as a hole is dug and covered) `glow_view` (a BlockGlow block drawn past white, cpu and gpu meshes) `glow_views` (a glow stone in a brick room) `lamp_views` (a street lamp's glowing glass in a stone cave), clamp, bloom and tonemaps: bsh/tools/view_glow.sh [--lamp] |
| Backends | `bash bsh/compare_backends.sh [--soft] [tests]`: each screenshot test on opengl and vulkan (real gpu), a markdown table of how much they differ and how noisy each is, results in [metrics.md](metrics.md) |
| Vulkan | `vulkan_clear` (frames clear, read back, carry on after a read back; no validation errors) `vulkan_shaders` (every program's uniforms inside its reflected blocks) `gpu_mesh_minimal` (one voxel, one upward face, exact vertex positions; `--vulkan` on host or adb) ([plans/vulkan.md](../plans/vulkan.md)) |
| Rendering | `vox_instance_overlap` (pure shared detector: distinct, quantised, deliberate duplicate, triple and unsorted mixed positions; grass_overlap uses the same helper) `post_processing_toggle` `post_processing_toggle_raw` (the Video setting switches the same live camera between its screen texture and direct drawing, then back, starting with post on and off; before, after and restored screenshots) `coop_skybox` (two manual direct-screen cameras, one skybox drawn round each, no game or players) `particles_render` (an emitter's magenta particles show in the view) `particle_glow` (Brightness 3 particles past white, brighter than 1's) `instance_views` (model_views drawn instanced, the vox instance shader) `gpu_restore` `gpu_restore_game` `gpu_links` (gpu objects let go of and made again, live counts) `lines_spawn` `lines_render` `skeleton_render` `vox_instance_render` `terrain_render` `mesh_colors_wait` (a remesh waiting on its lights keeps its old colors on the gpu) `block_vox_light_sampling` `block_vox_lights` `model_views` `body_views` `punch_views` `walk_views` `outline_views` (camera outlines on then off: lines round models, a see through slime's ring, the background untouched, the setting unsupported only where it can't run: doc/plans/outlines.md) |
| Models | `wfc` (wave function collapse: patches, seeds, rules) `model_nodes` (fill, box, paint, sprinkle on voxels) `model_shapes` (realm models: one piece, mirrored, head's neck and eyes, chest without a pinch, cookie chips and crumbs) |
| Cameras | `xr_stick` (manual floor and wall, fixed frame times; the complete two-legged body, eyes and view scale settle before the first speed sample) `xr_frustum` (288 fixed eye corners through the production angle union, projection and planes) `xr_frustum_world` (the moving-head simulator soak, a game test) `camera_viewports` `camera_projection` `camera_orthographic` `camera_look_at` `camera_viewport_spawn` `camera_split_screen` `camera_downscale` `camera_frustum` `camera_filter` `eyelids` `hdr_target` `hdr_bloom` `hdr_viewport_bloom` (bloom through a viewport camera's screen texture) `hdr_output` `hdr_output_switch` (hdr10 output's pq encode, `--vulkan`) `hdr_output_screen` (greyed and off on an sdr screen, `--vulkan --visible --hdr`) |
| Sound and music | `sound_mixer` `sound_formats` `sound_instruments` `sound_balance` `voice_sounds` `hit_sounds` `hit_sound_links` `music_*` |
| Body and gear | `parts` `clothes` `npc_skeletons` `arm_reach` `guard_pitch` (the raised guard looking up and down) `punch_motion` (a bare skeleton's guard, pulled back elbow, reach and fist at the hit) `held_view` (a held block from first person, in the void) `held_item` `held_block` `free_roam_pose` (the pose kept while the camera roams) `dialogue_aim` (the view at a speaker's head's middle) `mirror_hat` (the mirror follows a hat changed) |
| Text and ui | `text_data` `text_order` `font_glyphs` `font_fill` `font_glyphs_fill` `texture_lines` `load_lids` `mouse_click` `ui_leaks` `tooltips` `options_toggle` `options_disabled` (a greyed setting: its toggle not clicked, its slider not dragged or stepped by a gamepad) `scroll_wheel` `list_order` `ui_layout` `exit_menu` `exit_game` `options_tabs` (the options menu's tabs, a window of tabs) `all_items` (the all items cheat gives every realm item) |
| Game | `load_games` `player_spawn` `continue_game` `end_game_cleanup` `stream_npcs` `npc_attacks` `body_drops` (a death drops a body part rarely, not the whole body) `villager_guard` (a villager fights a slime it sees) `slime_tentacle_wall` (a wall stops a tentacle) `npc_speed` (a slime slow and slow witted, a villager quicker) `population` `region_population` `npc_leash` `player_respawn` `footsteps` `arms_in_step` `parts` `action_wheel` `item_split` `resume_no_punch` `crouch` `walk_bob` (the head bobs once a step, smoothly) `auto_jump` (walking into a step jumps onto it) `doorway` `step_gap` (jumps up a step into a gap 2 blocks tall, a house's door) `bed_wake_pad` (a gamepad asleep: Wake selected, A wakes) `bed_respawn` (faster regen asleep, respawns at the bed) `split_screen_game` (coop joined on the menu, a new game in the whole world at Block Res 5: the players' bones alike) `gravity_cube` (a gravity cube's field, bodies flipped) `gravity_cube_model` (its blueprint: seeded, windows, neon) `gravity_flip` (a character flipped onto a ceiling: upside down, its heading kept, jumps down) `gravity_cube_vode` (a placed cube plays its frames, its on ones once on) `pickup_pop` `editor` `touch_play` `touch_actions` (a tap on an action icon selects it) |
| Local coop | `coop_streamers` (terrain lods from the closest player's streamer) `coop_skybox` (a skybox round each camera) `coop_homes` (players spawn at their own homes in one town) `coop_billboards` (3D uis face each camera that draws them) `coop_saves` (each player its own save, player2.dat) `coop_continue` (a saved coop game, each loads at its own position) `coop_gamepad_reconnect` (a gamepad unplugged and back in, its player gets it) `coop_join_continue` (a new second player in a loaded game, in the first one's town) `coop_map_markers` (the other player on the minimap, on its edge when far) `coop_respawn` (the second player dies and respawns, the first plays on) |
| Quests | `quest_tracking` `quest_dialogue` |
| Networking | `network_ip_endpoints` (byte4, sockaddr and endpoint text) `network_udp_loopback` (a net player's connect makes the room a connection for its endpoint) `network_udp_queue_drain` (a message then connects, from two players in one frame: every datagram drained, a connection each) `network_room_reconnect` (connecting twice keeps one connection) `network_room_rebind` (a deleted room's port opens again) `network_reliable_resend` (a reliable packet to nobody resent till a room acks it) `network_packet_filter` (a reliable packet queued once, unknown and broken ones never) `network_discover` (a browsing net player lists a host's room once) `network_room_join` (two joins: peer ids, the realm seed, each hears of the other) `network_transform_relay` (a transform relayed to the other peer, no echo, stale and broken ones dropped) `network_peer_leave` (a peer leaving is gone from the room and the others) `network_body_follow` (a peer's body steered to its position, turned, put there when far) `network_menu_rooms` (Multiplayer lists a room, its footer's Host picks how) `network_join_game` (a room's row joined: its realm loads, the character streams to the room) `network_host_game` (a hosted game's room, a client's body in it, the pause label) `network_voxels` (block edits: a host's reach its client, a client's applied and echoed, a peer joining is sent them) `network_pair` (two seeded processes: a host and a client, each sees the other's body move and the other's placed block; placement waits for its chunk and queue), rooms and players from their prefabs on loopback, see [networking.md](networking.md) |
| Streaming | `no_lods` (the setting refines and restores a stationary loaded column, including block-vox depth; new tunks start at their requested LOD) `stream_unload` (land the stream leaves is unloaded a little a frame, kept if the streamer comes back first) `stream_seams` (27 manual chunks, exact border counts, LODs on all axes, staged replacement, edits and liquid; actual cpu or gpu meshes against an independent oracle on transition and settled frames) `stream_seams_world` (the procedural streaming soak, a game test) `chunk_mesh_flicker` (the procedural walking soak, a game test: no chunk blank, no gpu mesh drawn half built, no seam where a chunk changed, no light dip or step as lods swap) `lod_light_flash` (27 manual chunks, adjacent refines, unload/replacement and coarsening: drawn-face flashes, early light bakes, never-lit chunks and the swap's neighbour-light wait) `lod_light_flash_world` (the far-16 procedural walk, a game test; 17906 flashes before its fix, 0 after) `lod_flyby` (a camera flying the terrain, recorded, its frames' blinks and light pops: `bash bsh/tools/flyby.sh`, unfinished, todo) |
| Performance | `perf_terrain` (terrain alone, no player, npcs, hud or particles: its load, 8 seconds idle, 6 stream steps,
each phase's frames; the cleanest numbers for terrain and meshing, `tst/perf_terrain.ppm` its view) `perf_idle` (idle rendering: frames a second standing still once streaming settles, either backend; was `render_fps`, numbers in [metrics.md](metrics.md)) `perf_stream` (stream remeshing: how long each chunk step takes to settle, the frames while it streams; reading
both: "Reading the perf numbers" below) `perf_fly` `mass_spawn` `mass_delete` `physics2_perf` `physics3_perf` |

Perf runs: compare on the same land and machine state. `zox_tst_seed=666` gives new games a fixed seed (random land
swung perf_fly 319 to 851 frames), `--stress --far 8` the user's far distance, `--gpu` the real gpu (stop ollama first,
it shares it), e.g. `zox_tst_seed=666 bash bsh/tst.sh perf_fly --gpu --stress --far 8`. perf_fly logs the queue, its
slots by kind and the near lod latency (doc/done/streaming.md).

### Reading the perf numbers (perf_idle, perf_stream)

Scale changes the numbers: a tiny world has none of the far lods that are most of the terrain. Run alone, the
streaming perf tests (tst.sh's `perf_tests`) run at far 8; in a full run (`all`) they're tiny, a smoke run. Each logs
its scale first (`<test> scale [opengl] far [8] vertical [3] meshing [cpu] build [debug]`), marked when it's small;
compare numbers of the same scale and build only. For the game's full distance: `--far 16 --release`. `perf_meshing`
doesn't stream: its numbers are the same at any scale (doc/results.md, Meshing speed).

`perf_terrain` logs the same block three times, `perf_terrain load`, `perf_terrain idle` and `perf_terrain stream`,
with the load's settle time and the steps' (a world with only terrain in it: use it for terrain and meshing numbers,
the others for the whole game). Both others log one block from `src/terrains/voxel/tst/frames.c`, labelled with what was measured (backend, far, vertical, cpu or
gpu meshing). `perf_idle` measures 8 seconds standing still once streaming settles (idle rendering), `perf_stream`
every frame from its first chunk step to its last settling (stream remeshing):

```
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: steps [6] settle in seconds average [0.267] fastest [0.242] slowest [0.300]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: frames [162] in [1.60s]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: fps average [101.2] 1% low [53.3]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: frame ms fastest [4.12] median [9.62] average [9.88] 99th [18.08] slowest [18.75]
perf_stream [vulkan] far [8] vertical [3] meshing [gpu]: frames over 16.7ms (under 60fps) [5], over 33.3ms (under 30fps) [0]
```

- `steps` (perf_stream only): the player moves a chunk at a time; a step settles when streaming moved, and no chunk is
  generating, building sides or meshes, or swapping lods. Lower is better.
- `frames`, seconds: how many frames were measured, over how long (more frames, steadier numbers).
- `fps average`: frames / seconds. `1% low`: the slowest 1% of frames' average, as fps (what stutter feels like).
- `frame ms`: fastest, median (the usual frame), average, 99th percentile (1 frame in 100 is slower), slowest (the
  worst spike).
- frames over 8.3ms (120 fps, the target: steady frames, VR), 11.1ms and 13.9ms (90 and 72 fps, headsets), 16.7ms
  and 33.3ms (60 and 30 fps).
- the test's own time is left out (`zox_tst_frames_exclude`): perf_stream and perf_terrain walk every chunk each frame
  to see if streaming settled, ~13ms a frame at far 32, which was counted as the game's before 2026-11-21.
- profiled (perf_stream, perf_terrain's stream, `--profile`): a system's time is its longest run on one thread (its
  biggest piece of work), the frame's systems time the union of their spans (`zox_sys_on_begin` to `zox_sys_on_end`,
  test builds), an average frame split into systems, merges, observers and the rest, each slow frame's largest gap
  between systems (a big merge shows there), and systems with no span (their time is only flecs' estimate).
- `perf_idle` also logs the chunk meshes and vox instances a frame draws, and fails if standing still dirties any chunk
  mesh. This separates redundant rebuilds from the cost of drawing the settled geometry.

For numbers to compare: a release build on the real gpu, the same seed and land, nothing else running:
`zox_tst_seed=666 bash bsh/tst.sh perf_idle --release --gpu --nouis --stress --far 8 [--vulkan] [--gpu_meshing]`
(`--far 32 --vertical 4` for a big world). Results go in [metrics.md](metrics.md).

The full list with descriptions: the comment at the top of each test, or `bash bsh/tst.sh list`.

## Looking at blocks and models
- A model or block model: `bash bsh/model.sh <name>` (tst model_views, 4 views on gray) -> tst/models/<name>.png
- An animated block (water): `bash bsh/tst.sh block_frames` -> tst/blocks/<block>_frames.ppm, its frames in a row,
  its first tiled 2 x 2 (seams) and its last then first (the loop); checks they change, loop and tile
- Water in the world: `bash bsh/tst.sh sea_level` -> tst/sea.ppm and sea_later.ppm, looking down at open water
- Chunks without terrain: zox_tst_chunk3_parent_ready (src/lights/tst/chunk3_parent.c) makes a realm, then a chunk
  parent of its own with 3 x 3 x 3 all air chunks, lit (the top layer under the sky); edit them with their
  VoxelNodeQueue, find blocks by what they are (zox_tst_chunks_block: material, light). For lights, meshes and edits
  in and between chunks: no streaming to wait on (tst water_light, chunk_uvs). It returns 0 again while an edit
  meshes and lights, so a test edits then waits on it, not on a time
- The world without a player: zox_tst_world_ready (src/controllers/tst/world_only.c) makes a realm and terrain on
  the main menu (register the test with zox_tst_set_setup(name, NULL, 1)); nothing streams until the test adds a
  streamer: spawn_streamer, or a camera (spawn_viewport_camera, prefab_add_streamer, StreamLink to the terrain),
  with StreamerLevel 1 (0 streams regions and towns only); for a picture, nohud and the menu view's RenderDisabled
  (tst sea_level: one camera; tst two_streamers: two streamers, the terrain streams round each)
