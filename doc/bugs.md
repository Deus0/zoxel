# Bugs
Bugs, failing and flaky tests, and play test findings. New features are in [todo.md](todo.md), refactors
and optimizations in [refactors.md](refactors.md). Fixed items move to [done.md](done.md), with a line on the
cause and the fix.

**Contents:**
- [Tests](#tests): [Flaky broken tests](#flaky-broken-tests), [Test fixes](#test-fixes), [Game tests to reduce](#game-tests-to-reduce), [Other test failures](#other-test-failures)
- [Play test findings](#play-test-findings)
- [Game bugs](#game-bugs): [Terrain, lods and lighting](#terrain-lods-and-lighting), [Rendering](#rendering), [UI, editor and input](#ui-editor-and-input), [Memory and shutdown](#memory-and-shutdown), [Gameplay and physics](#gameplay-and-physics), [Generation and towns](#generation-and-towns), [XR](#xr), [Platforms](#platforms), [Zixel](#zixel)

## Tests
Failing and flaky tests. Each: what fails, solo or only under load, what's known.

### Flaky broken tests
Current nightly/release blockers; keep here until a full github run passes. Run 111's two failures are first; older
intermittent failures remain below.
- map_pixel: one of [11520] texels differed after the one-block shift (ci run 111); fixed locally by retaking the before
  picture if TunkMapsVersion changed during the comparison, awaiting a full github run
- xr_sim_eyes: the coloured skybox initializing was counted as ground, and an old roam rotation could outlast a camera
  turn; fixed locally with a grey-sky fixture, consecutive screenshot state and roam reset, awaiting a full GitHub run
- glow_views: screenshots could precede the lit room mesh's upload; the fixture now waits for that mesh, awaiting a full
  GitHub run
- lod_light_flash: reused chunk slots kept their old draw timestamps, hiding neighbour changes from the flash oracle;
  reset on unload and respawn, awaiting a full GitHub run
- terrain_meshing_depth5: streamed terrain could stall before its view; the manual 27-chunk fixture now covers depth 5
  in a few seconds with the same nonblank-view assertion, awaiting a full GitHub run
- block_vox_lights: the darkened chunk's meshes didn't rebuild their light colors, [107.3] to [107.3] (ci run 101);
  run 100 instead had only [0] of [7] inner minivoxes go dark after their chunk's lights did
- guard_pitch: looking [60] degrees up, the palm faces [-0.76 0.65 0.06], the thumb [0.65 0.76 0.01], not in and up
  (ci run 101)
- grass_overlap: segfault in zox_tst_overlap_log < zox_tst_overlap_count_copies < zox_tst_grass_overlap_ready (ci run 100)
- punch_wind_up: nearby NPC melee hits counted as the player's, and 0.1 seconds could be less than two CI frames;
  hits now use PlayerLink and a two-frame bound, 5/5 repeats plus the initial run, awaiting a full GitHub run
- block_health: unrelated mesh revisions broke the global index-total assertion; the test now compares the affected
  block's drawn faces before and after healing and checks gaps by that voxel, 16 checks in both crack modes, awaiting a
  full GitHub run
- tables_stream: ordinary dialogue targets made [221] tables over [200]; the guard now allows 250 and two chunk steps,
  locally 148 at most, awaiting a full GitHub run
- terrain face regression: shared voxel_border tiles now subdivide partial mixed-LOD faces on CPU and GPU; focused exact
  tests cover all six directions and depth 5. Moving tests assert missing and stable excess faces separately; the current
  source still needs a fresh PC playtest because the user saw extra faces during earlier iterations
- gravity_cube_vode: stalled with no progress for [40s] waiting for the cube's block vox to spawn and play its frames
  (ci run 102)

### Test fixes
Failing tests from full runs, worked through slowly; making tests smaller and faster is ongoing too (onboarding
section 7, doc/engine/tests.md). Each: what fails, solo or only under load, what's known.
- water_splash (ci, 2026-11-29, now and then; passes here and in ci's runs before and after): "[0] splashes falling
  into the water, not one"
- tst stream_seams_world on 4 cores (zox_cores=4, ci's): 1 to 3 cells a run between two settled chunks at one depth, a hole
  or a hidden face, both +y at chunk [2x0x5] (2026-11-30, 3 runs in 5; before the day's swap waits too): a voxel
  of the chunk over changed and the one under's mesh never followed. Passes with all cores
- a lod swap waiting on the lights round it (chunk_mesh_ready) lets its old mesh build again meanwhile
  (chunk_mesh_hold_system, for holes beside it): relit from the chunk's finer lights it's lighter, its swap's light
  come early (tst lod_light_flash_world counts it apart). Rebuilding the old lod mid swap is wasted work too
- tst lod_light_flash_world on vulkan: [11] faces dark then lit 1 run in 1 (2026-11-30; gl 8 of 8 since the swaps wait on
  the lights round them), i.e. chunk [3x1x-2] dir [3] [195] to [255] after [17] frames; it flaked before too
- tst lod_swap: a hole 1 run in 10 (2026-11-30, gl): a material's mesh at depth 1 shown with no faces as it rebuilt,
  swapped to from depth 4 (306 faces)
- game test npc_talk: the fake mouse's right button (zox_tst_mouse_right) never sets TriggerActionB while playing
  (player3d_trigger_system's ZevicePointerRight), so it sets the trigger itself; find why, then press it
- 2026-11-24 full runs: 391 of 395 pass (the rest pass alone, flaky under load: stream_seams, tables_stream,
  punch_wind_up, map_pixel, door_save, town_furniture)
- xr stick facing a flat wall directly: the body's own shallow collision bounds can put the near-plane probe in the
  wall even with no stick lead; the original angled staircase wall doesn't. Head-in-wall fading is still not done
  (doc/tech/vr.md): decide the body clearance / fade behavior together and give direct penetration and recovery a test
- block_vox_lights --vulkan (2026-11-28, solo): stalls waiting on settled minivoxes, before the light split too
- town_view (2026-11-28, solo, some seeds, i.e. 619665966 and 723353684): "no town in the player's region"; HEAD
  before the day and night work fails seed 619665966 too, its towns' generation, not rendering
- outline_views on vulkan (2026-11-27, every run, before the day's hdr work too): "few pixels outlined [3747]"; gl passes
- dig_light on vulkan (2026-11-27, every run, master too): "the hole's faces never showed (0 of 5)"; gl passes
- bed_sleep (2026-11-27, solo, 1 run in 5): "asleep it isn't still: DisableMovement [0]" on climbing on, then
  "getting off it can already move"; the next 3 runs passed
- chunk_mesh_flicker, stream_seams: rare seams left, doc/plans/chunk_lods.md
- zeland's tests (2026-11-29): tst.sh ran zoxel's binary for every zox_tst_game till now, so these were never run on
  zeland's. poly_character stalls "waiting for: the character to land on the island" (a capsule on a poly terrain,
  never grounded at rest); zeland_player_views: "[player_view_1.ppm] is one colour", the second view shows nothing.
  ci tests zoxel only, run them with `zox_tst_game=zeland bash bsh/tst.sh <name>`
- aesthetic_town, aesthetic_particles: the player spawns after ~80s (far 16), slower since b53bd6fac's light budgets
- coop_pause: its shared canvas only sometimes takes a low id (logged), a sure way needs flecs: ask first
- worlds: tests on the whole game get a random world each run, so some fail only on some worlds; give a test a seed
  (zox_tst_seed in its setup, as vegetation_chunks) where its check needs a kind of land
- making them faster: the biggest test times first, a world of their own or the void where they don't need a player
  (onboarding "Small and fast"), keep the latest times to compare (doc/results.md, by module: done to ui)
- every realm's wave function collapse (4 chooks, 4 pengus) takes ~2.6s of a debug realm's ~3.5s, in an observer on
  the main thread (models/eve/wfc.c): every test with a game or the void waits on it. On worker threads (a system, or
  the 8 models in parallel) it'd be a fraction: ask first, it changes how model nodes run

### Game tests to reduce
Game flow tests failing in full runs (local or ci), made game tests (`zox_tst_set_game`, out of `tst.sh all`,
`bash bsh/game_tests/run.sh <name>` runs one). Each needs a minimal test of the same check (doc/plans/tests.md,
doc/howto/tests.md), then the bug fixed there; the game test stays a tool, or goes if the minimal one covers it.
- item_split: its stack split on an inventory window alone (no pause, no game). Its pause never came (every run):
  it paused while the game was still in play begin, ignored; it now waits for the game playing
- end_game_cleanup: "entities left after ending a game [4099], the game before [4096] (+3)". Find which 3 (their
  tags or prefabs), then a test spawning just what owns them and ending it
- lod_swap: "[1] times a chunk drew nothing the frame after it drew (a hole)". One chunk in a chunk3 parent
  (zox_tst_chunk3_parent_ready) swapped between lods by hand, checked to draw something every frame
- place_hit: "it never swung (aimed at the ground? stage [2])". A void player (zox_tst_void_setup) holding a block,
  its place action triggered: it swings, whatever's under it
- navigator: "Start again didn't resume the game, the pause menu gone". With item_split's pause menu test: its Start
  button pressed by a navigator, the player state back to playing
- walk_bob: "the head turned [37] times in [11.6] steps, more than down and up once each". A body in the void walked
  at a set speed by the test clock (fixed dt), its head's bob counted per step
- block_vox_hits: 17 of 37, "a ray at door [0]'s top from the side [1 0] hit [door filler], not its top". A door
  block vox in an air chunk, rays at each face set by hand (no town or npcs)
- furniture_rotation: "a ray onto bed [2]'s base hit [none] at [27.86] blocks". A bed vox in an air chunk at each
  rotation, rays at its base
- coop_homes: "player [2] spawned [1.6] blocks from the closest home's door". The spawn spot picked for a player
  from a town map set by hand (its function, no second player or split screen)
- physics_turn: "by physics it fell behind the mouse [0.195] of [0.640]". A body turned by physics at a fixed dt
  (physics/tst/common.c) against the angle the mouse asks for
- xr_body: "looking about the feet moved [0.048338]"; xr_lean: "the eyes went into the body [5] frames". The xr
  body in the void (zox_tst_void_setup with the xr sim's head), the head turned and leant by hand, feet and eyes
  checked, no menus or game
- xr_play: "still dark playing [0.54]". The fade from the menus into play on its own: the eyelids' state at play
  begin, stepped by frames
- split_screen_game (ci, killed at 200s): two players from the menus into a game, "No Mouse Found on player"
  (controllers/sys/game.c) logged. A second player's devices and canvas spawned alone, then its split view checked
- block_crack_light (ci only, llvmpipe): "it never got its crack vox drawn and seen (stage [2])". A crack vox in an
  air chunk lit by hand (vodes3/fun/lights.c), its face lights read, no player or test level
- bed_sleep (ci; locally 1 run in 5, below): "asleep it isn't still: Sleeping [1] DisableMovement [0]". A body put
  to sleep on a bed vox by its event, its tags checked each frame
- home_foundations (ci): "[59] columns of homes' rooms are filled in". A home's room built from a town map set by
  hand, its columns checked, no whole town or player
- block_break_player (ci, now and then): "break [4] still has voxel [45] and GPU faces [0] after five seconds". A
  block hit to breaking in an air chunk (its health, the chunk's edit and its gpu mesh), no player or game
- feet_planted (ci, now and then): "walking, the feet stayed planted [0.171469]". A body walked at a set speed in the
  void by the test clock, its feet's steps checked
- dialogue_aim (ci, now and then): "the view is [2.39] degrees off the npc's head's middle". The view's aim at a
  head from a body and a camera placed by hand, no npc spawning or talking
- third_person_inputs (ci, two runs): "touch dragged right turned the view [-0.22] radians right". The orbit
  camera's turn from a drag set by hand, its sign and size, no level or player spawn
- town_view (ci, and some seeds, Test Fixes above): "no town in the player's region". A seed with a town by its
  start (zox_tst_seed), or the town's generation checked on a region set by hand, then its view
- particles_render (ci, once): "the particles weren't drawn: [782] magenta pixels, [782] before". Particles
  spawned in front of a camera in the void, their pixels read, no game or player
- realm_pause (ci, once): "resumed, the screen's middle is black [32.7]". A realm's clock paused and resumed on its
  own (realm_clock), what draws after, without the pause menu's flow

### Other test failures

- tst navigator_grid flaky (2 runs in 3, 2026-11-28): the stick right stepped two cells once (its repeat timing)
- tst item_split times out waiting for "paused" after button_event_pause_game (on master too, 2026-11-27): likely
  the same as resume_no_punch below
- tst input_focus_lifecycle fails: "first click did not activate text input" (on master too, 2026-11-26)
- tst.sh removes /tmp/zoxel_nosaves_<pid> folders whose pid isn't alive: in a sandbox with its own pid namespace
  (codex exec) every other running test's pid looks dead, so a parallel test lost its save folder mid run
  (coop_respawn_navigator, 100 save errors, 2026-11-26)
- tst resume_no_punch times out waiting for the pause menu (on 4e9f9fd3c too, 2026-11-26)
- tst outline_views --vulkan fails on lavapipe (software vulkan): gpu meshed skeleton meshes drawn with the outline
  mask pipeline (a second, integer colour attachment written) don't show at all; cpu meshed ones do
  (--vox_cpu_meshing passes), and on radv (--gpu) all of it draws and passes. Not found yet: a lavapipe bug, or
  undefined behaviour lavapipe shows
- tst gpu_restore fails on master (2026-11-26, gl): the picture's average colour changes after the restore (36 to
  40); gpu_restore_game too, and camera_filter (cubes not drawn) failed alone on 2026-11-23
- tst block_vox_hits failed once on vulkan (15 of 72 rays at doors' tops), then passed 4 times; once on gl (6 of 72)
- Block voxes never spawn on the test level (zox_tst_level_setup: BlocksSpawned stays off, even in the player's
  chunk), so tests of them use a game (tst doors) or a no-player world of their own (gravity_cube_vode)
- tst end_game_cleanup fails every run (2026-11-21): the entities left after ending a game differ from the round
  before (+8 to -208), also on a7d8d3ff0 (before that day's work); see Game tests to reduce for the latest
- tst lod_swap fails about 1 in 4 (2026-11-21): "[1] swaps drew a mesh with its light colours unbuilt (dark)", also
  on 36f54ad2c
- tst door_rays fails about 1 in 2 (2026-11-21): "closed, [0] rays at the door found its neighbour, [12] nothing"
- tst coop_pause (2026-11-20): on gl "resumed, player 2's screen is still dark", on vulkan "the shared canvas didn't
  reuse a low id" (the pause fades had just changed)
- tst quest_dialogue timed out once waiting for the player (the machine busy), passes alone; its first talk can take
  15s+
- tst npc_leash flaky: the npc walks away from home (-x), passes and fails on the same commits
- tst player_spawn on vulkan with gpu meshing fails 2 of 6: "character is inside a solid block [43]", likely the
  check's timing (the gpu mesh lands a frame later), not a real spawn in a block (2026-11-20)
- tst furniture_place stalled on "air in the player's chunk" (2026-11-18), passed 4 of 4 on 2026-11-20: rare or gone
- perf_stream and tables_stream sometimes fail: lod swaps don't settle in 20s
- tst eyelids fails on gl and vulkan alike (2026-11-20): shut, a spot at [0.80 0.50] is still lit, 37 of 100
- The vulkan release build crashed once in 5 perf_idle runs at far 8 with ZOX_VK_WORKERS=0 ("Segfault Detected" ~2s
  after the player spawned, 2026-11-20), never in debug: get a backtrace (a release build with -g)
- tst.sh runs the zoxel binary even with zox_tst_game=zedit (bin= picks bin/zoxel_*), so zedit_boot can't run there
- lint_systems: chunk3_save_dirty_system and maps_dump_system lack zox_sys_on_begin/end (2026-11-23)

## Play test findings
From playing the game: confirm, reproduce in a test, then fix.

- play test 2026-12-01:
	- resizing a window moves its opposite edge again (a regression); cover each grabber with a test that the
	  opposite edge stays anchored
	- npc fireballs fly too fast; tune their projectile speed and cover it with an npc skill test
	- towns have too little grass; check the town population's and biome's grass spawn density
- play test 2026-11-20:
	- cloth sticks to a forearm: part of the shirt follows it (a shirt should move as one piece)
	- the crack overlay is missing in coop (the second player's screen), not reproduced: tst coop_block_crack shows
	  both players' cracks, software and --gpu. Hit by melee or a skill? Near the first player or far? Which build?
	- "talk to someone in town": the tracker didn't mark off the first quest (likely the stale tracker, fixed
	  2026-11-20: check)
	- players can talk to each other, but the second player didn't take part
- The second player flying away, off the minimap, crashed the game (2026-11-19), not reproduced: tst
  coop_map_markers flies them 6000 blocks off (tiny, the whole world, --stress) without a crash. Which build and
  platform, was the map open, flying up or along?
- A crash switching windows (2026-11-19), not reproduced: tst navigator_inventory and coop_navigator switch fast (RB
  and LB) with an item in hand and a tooltip up; no core dump left. How were they switched (keys, mouse, gamepad),
  in split screen? Maybe the gamepad item pick up abort (fixed in a179f4344); coop_respawn_navigator (a death and
  respawn first) doesn't crash either
- The cookie gather quest failed: now talking to a villager in a town finishes it wherever the player stands (was:
  inside the walls only); critters don't count. Talking still needs first person (dialogue_begin.c). Should critters
  talk at all?
- Play test the clothes' skinning (fixed 2026-11-18, doc/done/skeletons.md): sleeves, shorts, the shirt moving with
  the parts under it; Paint Weights (debug settings) shows each bone's colour, bash bsh/poses.sh --weights
- 3D huds in XR:
	- the stats panel, actionbar and minimap spawn in the same spot
		- the stats panel: spawn it over your right hand when you look at it for a few seconds, fade it out after
	- the actionbar should stay below your head, so you see it looking down; it didn't follow the player
	- the minimap: remove it in XR for now (the map is there), keep it in the normal game
	- uis sometimes spawn overlapping the taskbar, and not always in front of the camera
	- billboards are rotated: align them to the camera; tests for billboards, polish them
	- tooltips in 3D look wrong
	- last: a 3D mouse option, switched to when the stick moves it

## Game bugs

### Terrain, lods and lighting

- Npcs beyond the near distance show at lod 0, as giant blocks: hide them instead
- Physics on lower lod chunks used to glitch; check whether it still does
- Seams still flash where lods meet while walking, rarely (doc/plans/chunk_lods.md)
- Hidden faces where two chunks first show (2026-12-04): `chunk_mesh_flicker --release` (software GL, CPU meshing)
  failed 3 of 6 and 2 of 4 runs on master with 64 to 1024 stable hidden solid faces: a whole border face (16x16 at
  depth 4), both chunks "swapping [0] to [4]" (first reveals, the same depth), vertical neighbours too. A shown mesh's
  border built open against a chunk that had nothing shown yet stays drawn till something rebuilds it; the lod start
  rebuild (`stream_tunk_distance`) heals some of them, skipping it failed 9 of 10 runs with seams too. Deferring
  commits beside a same-frame commit didn't help (doc/tech/experiments.md). Next: log, for the mesh drawing the stale
  faces, when it was built and what plan it read for that neighbour, and whether the neighbour's first group included
  it
- Lights at lods (2026-11-23): tst chunk_mesh_flicker logs steps as lods swap (a coarse lod's upward faces lighter
  than a fine one's, 27 to 238 at the coarsest: one light a cell, its lit air's mean). Fix: a coarse cell's light
  from the air over its faces' own voxels, not its whole cell's; then play test the dark flicker flying (vulkan)
- Grass shows overlapping copies, two lods at once (rare): tst grass_overlap (vodes3/tst) sees no copies at the same
  position yet; compare by block cell next (an offset copy, i.e. another lod's scale)
	- seen only loading a saved realm, not in new games: maybe a race with lod changes
	- the load had broken the tilemap (water) at the time
- The "no lods" option (users use it) is broken: fix it, with a test
- The game crashed with lighting turned off: a test with the setting off
- Flying into a chunk disabled for having no voxels disables the player too
- Blocks placed at the top of the world show no faces (old): a test for it
- A house's inside was mostly bright, loading a game (play test 2026-11-15): half the house fully lit, as if its
  light was worked out before the house was placed, or not again after (seen with light gizmos)
	- light isn't saved, it's rebuilt on load (src/lights/lights3/sys: refresh, sunlight, editing, flood)
	- needs: a real save (zox_tst_save=<realm folder>, from the play machine) and where the house is
	- then a tst load_light: load it, find the enclosed air in the house, compare it to a sealed room's light
- Columns left behind a moving streamer aren't removed: only the ones it reaches past the far lod are (corners), the
  one straight behind it stays (terrain_stream_system)

### Rendering

- The debug label's font disappears now and then and comes back; maybe its meshes lost while streaming (memory?)
- The cube mesh doesn't come back after alt tab (gpu restore?)
	- tst gpu_restore (menu, dispose and restore with the gl context kept) restores it fine: android's lost context?
	- 2026-11-20: a restore missed the lines, particles and 2D square materials (globals), bone index buffers, the
	  instance ubo and disabled (lod) meshes, all fixed; play test on android again
- Cube lines (DebugCubeLines, geometry/lines/lines3): their faces from the block's visible sides, drawn over the
  overlays (depth test off)
- The chunk bounds debug lines are broken

### UI, editor and input

- The mouse doesn't go over the shared player canvas: put the mouse on its own canvas over the others
- Alt tabbing: input stops working on return, mouse raycasting especially; on windows the mouse stays locked
- Release builds carry many debug uis: finish the terminal ui (an input field, log lines, /help) and move the debug
  uis behind it (/testui, gizmos)
- The crosshair flickers its size too fast: smoother animations, one for npcs and one for terrain or air
- The third person camera is buggy: a rework (refactors.md has the orbit), following more naturally behind the
  player, the switch between first and third person without edge cases
- The editor's hierarchy scrollbar is broken, and goes into the header
- Inspector buttons' text goes outside their size: buttons sized to their text, with horizontal scrolling in the
  scroll area when it's wider
- Gamepad navigation finds the wrong neighbours: pick them by position, across every interactable in the canvas
- Virtual list: respawned slots (ListVisible changed, i.e. a dock resize) show empty for a frame before they are
  bound; spawn them hidden until their first fill

### Memory and shutdown

- Deleting a big terrain (render distance 32) hung, though it finished in the end; deleting one while it spawns
  crashes. Maybe a destroy tag, the delete moved to its own phase
- A memory leak in realm generation, while vox models generate (colour spawning): find it with valgrind on x86
- Exiting a game loops endlessly, stuck disposing the terrain: by elimination (meshes, vodes, npcs, lights, chunks
  turned off) a tunk or region hashmap's disposal hangs. Reproduce by spawning and destroying terrain in the main
  menu. A spinlock in the octree types' root would fix it, a big refactor
- Memory: ~6mb still lost in a test run (AddressSanitizer, build.sh --debug --memory: finalize_arrayd float3, float2
  and int from the mesh builders, TextureData resizes, wav data)
- The heap grows ~22mb a game ended and started again (tst end_game_cleanup); entities, gpu buffers, textures and
  tables don't: trace allocations (glibc mtrace, or a flecs os api malloc hook) to tell a leak from flecs pools
	- could flecs own our mesh data (vertices, indices, colours, uvs are malloc'd arrays in components)? Flecs
	  allocators, or sparse or vector components with hooks: it might fix the growth, and free on delete

### Gameplay and physics

- A bed's respawn point (HomePosition on the player) is lost on load
- Opening a door swings it through blocks next to it; its collider should follow its mini voxels as it turns
- Tentacles pierce through terrain
- Spawning inside blocks: check for it when spawning, and test the unstuck system (with no clip, i.e. after a
  teleport into the ground)
- The raycast flickers between blocks: when the camera shakes it shuffles between cubes; once a ray went past the
  first block of a chunk, round the first chunk. Ideas: cast from a fixed position, not the moving head; 4 rays
  compared (a square cast); a fixed rotation integral
- Footsteps are hard to hear unless very loud: the balance, turn the music down a little?
- Placing the last block lowers the raised arm before its animation ends
- Body items can go in any slot: check a slot's type before placing (a hand in an arm slot?)
- An item's count goes up before its world item reaches you
- A long pause breaks physics: test big frame times

### Generation and towns

- Houses float: lower them onto the ground
- One seed should always make the same world
	- done (594b25b10): rand has a state each thread (zox_rand, zox_srand), so block models seeding and drawing
	  on workers no longer change each other (one seed made two worlds, tst screenshot alternated)
	- left: what generates from zox_rand without zox_srand first takes the thread's last state, so depends on
	  which thread and what ran before: find the world's generators that don't seed (towns, npcs, items, vegetation,
	  dungeons, names) and seed each from the realm's seed and its position or id
	- gameplay rand (ai, drops, particles, sounds) can stay unseeded
	- a test: two runs of one seed, the realm's block colours, town positions and first npcs compared (seed_world)
- tst town_homes: now and then a door has no town road, with the curved walls (a door near the wall, the lines out
  of it leave the curve)
- tst home_foundations since the curved walls, 1 run in 4: once [59] columns of a home's room filled, once [2] steps
  taller than a block (a home near the curve: its wall's band or a road's ground?)

### XR

- XR on vulkan (--xr --vulkan, openxr/vulkan.c) is untested in a headset: check both eyes draw upright, and the [XR]
  fps log against the gl es build (2026-11-21)
- XR lag, what's left (the frame's start and the hands' timing are fixed, see done.md): needs a headset to confirm;
  if it's still laggy, read the headset's frame timing log ([XR] fps, openxr/render.c)
- XR lean feels 2-3 times larger than real life (on the build that slid the whole body): tst xr_body has it 1:1
  scaled at 72 fps, the body now leans its spine first (xr_lean_angle_max); check again in the headset

### Platforms

- Steam Deck controller (from the old bug list, unchecked since): R3 acts as start, the analogue triggers (RT, LT)
  don't work as buttons
- Window decorations (the SDL window's edge) are missing in windowed mode on the Khadas: test an sdl window and a
  wayland window, maybe compile sdl ourselves
- Web: npcs are missing; the debug build is stuck on loading a game (-O0 and verbose logs are too slow in a
  browser): use bsh/web.sh --release --logs meanwhile
- Android: the touch ui doesn't show in game (player_state_touch_ui; the device mode isn't set if the player
  didn't spawn). The android release build runs now (the crash was missing safety checks)

### Zixel

- Restore material2 when gpu resources are restored
- The 2D grid is broken
