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

- full test run 2026-11-21: end_game_cleanup, lod_swap, door_rays failed (details below)
- tst navigator_grid flaky (2/3, 2026-11-28): the stick right stepped two cells once (its repeat timing)
- tst item_split times out waiting for "paused" after button_event_pause_game (on master too, 2026-11-27): likely
  the same as resume_no_punch below
- tst input_focus_lifecycle fails: "first click did not activate text input" (on master too, 2026-11-26)
- tst.sh removes /tmp/zoxel_nosaves_<pid> folders whose pid isn't alive: from a sandbox with its own pid namespace
  (codex exec) every other running test's pid looks dead, so a parallel test lost its save folder mid run
  (coop_respawn_navigator, 100 save errors, 2026-11-26)
- tst resume_no_punch times out waiting for the pause menu (on 4e9f9fd3c too, 2026-11-26)
- tst outline_views --vulkan fails on lavapipe (software vulkan): gpu meshed skeleton meshes drawn with the outline
  mask pipeline (a second, integer colour attachment written) don't show at all; cpu meshed ones do
  (--vox_cpu_meshing passes), and on radv (--gpu) all of it draws and passes. Not found yet: a lavapipe bug, or
  undefined behaviour lavapipe shows
- tst gpu_restore fails on master (2026-11-26, gl): the picture's average colour changes after the restore (36 to 40)
- tst block_vox_hits failed once on vulkan (15 of 72 rays at doors' tops), then passed 4 times; once on gl (6 of 72)
- Block voxes never spawn on the test level (zox_tst_level_setup: BlocksSpawned stays off, even the player's chunk);
  tests of them use a game (tst doors) or a no-player world of their own (gravity_cube_vode)
- before committing 2026-11-23's lod work: tst all had 21 fail (other tests ran beside it); alone gpu_restore,
	gpu_restore_game (the picture's colour changed after a restore) and camera_filter (cubes not drawn) fail, sky_clouds and
	vegetation_chunks pass; highways, coop_skybox, scroll_wheel, navigator, place_hit, crouch, walk_bob, resume_no_punch,
	xr_play, xr_body, xr_lean not rerun. Suspect windows' get_time_ms fix (budgets now spent) or first meshes waiting
	for the lod swap; lint_systems: chunk3_save_dirty_system and maps_dump_system lack zox_sys_on_begin/end (older)
- full test run 2026-11-21 (320 tests): 5 failed, none from today's work
	- end_game_cleanup fails every run: entities after ending a game differ from the round before (+8 to -208), also
		on a7d8d3ff0 (before the day's work)
	- lod_swap fails about 1 in 4: "[1] swaps drew a mesh with its light colours unbuilt (dark)", also before the
		day's work (36f54ad2c)
	- door_rays fails about 1 in 2: "closed, [0] rays at the door found its neighbour, [12] nothing"
	- coop_pause: "the shared canvas didn't reuse a low id" (from 2026-11-20)
	- quest_dialogue timed out once waiting for the player (the machine busy), passes alone
- tst player_spawn on vulkan with gpu meshing fails 2 of 6: "character is inside a solid block [43]", likely the
	check's timing (the gpu mesh lands a frame later), not a real spawn in a block (2026-11-20)
- tst furniture_place stalls on "air in the player's chunk" (2026-11-18), passed 4 of 4 on 2026-11-20: rare or gone
- perf_stream and tables_stream sometimes fail: lod swaps don't settle in 20s (flaky before the test move too)
- Flaky: npc_leash (the npc walks away from home, -x, passes and fails on the same commits), quest_dialogue (the first
  talk can take 15s+)
- tst eyelids fails on gl and vulkan alike (2026-11-20): shut, a spot at [0.80 0.50] still lit 37 of 100
- tst coop_pause fails (2026-11-20): gl "resumed, player 2's screen is still dark", vulkan "the shared canvas didn't
  reuse a low id"; the pause fades changed today
- vulkan release crashed once in 5 perf_idle runs at far 8 with ZOX_VK_WORKERS=0 ("Segfault Detected" ~2s after
  the player spawned, 2026-11-20), never in debug: get a backtrace (a release build with -g)
- tst.sh runs the zoxel binary even with zox_tst_game=zedit (bin= picks bin/zoxel_*), so zedit_boot can't run there

## Play test findings
From playing the game: confirm, reproduce in a test, then fix.

- play test 2026-12-01:
	- resizing a window moves its opposite edge again (a regression); cover each grabber with a test that the opposite
	  edge stays anchored
	- npc fireballs fly too fast; tune their projectile speed and cover it with an npc skill test
	- towns have too little grass; check the town population/biome's grass spawn density
- play test 2026-11-20:
	- cloth sticks to a forearm: part of the shirt follows it (cloth should stick together)
	- the crack overlay is missing in coop (the second player's screen), not reproduced: tst coop_block_crack shows
		both players' cracks, software and --gpu. Hit by melee or a skill? Near the first player or far? Which build?
	- "talk to someone in town": the tracker didn't mark off the first quest (likely the stale tracker, fixed 2026-11-20: check)
	- players talk to each other, but the second player didn't take part
- the second player flying away, off the minimap, crashed it (play test 2026-11-19), not reproduced: tst
	coop_map_markers flies them 6000 blocks off (tiny, the whole world, --stress) without a crash. Which build and
	platform, was the map open, flying up or along?
- a crash switching windows (play test 2026-11-19), not reproduced: tst navigator_inventory and coop_navigator switch
	fast (RB and LB) with an item in hand and a tooltip up; no core dump left. How were they switched (keys, mouse,
	gamepad), in split screen? Maybe the gamepad item pick up abort (fixed in a179f4344); coop_respawn_navigator (a
	death and respawn first) doesn't crash either
- the cookie gather quest failed: now talking to a villager in a town finishes it, wherever the player stands (was:
	the player inside the walls); critters don't count. Talking still needs first person (dialogue_begin.c). Should
	critters talk at all?
- play test the clothes' skinning (fixed 2026-11-18, doc/done/skeletons.md): sleeves, shorts, the shirt moving with
  the parts under them; Paint Weights (debug settings) shows each bone's colour, bash bsh/poses.sh --weights
- play test (3D huds in XR):
	- the stats panel, actionbar, minimap spawn in the same spot
		- stats panel: spawn it over your right hand when you look at it for a few seconds, fade out after
	- the actionbar should stay below your head, so you see it when you look down; it didn't follow the player
	- minimap: remove it in XR for now (the map is there), keep it in the normal game
	- the uis sometimes spawn overlapping the taskbar
	- uis spawned in 3D are not always in front of the camera
	- billboards: align them to the camera, not rotated like now; tests for billboards, polish them
	- fix tooltips in 3D (see 3D tooltips look wrong below)
	- last: a 3D mouse option, switching to it when the stick moves it

## Game bugs

### Terrain, lods and lighting

- npcs outside nnear distance appear as lod 0, giant blocks, we should probably hide them instead
- physics on lower lod chunks used to bug (not sure anymore, might still glitch)
- seams still flash where lods meet walking, rarely: doc/plans/chunk_lods.md
- lights at lods (2026-11-23): tst chunk_mesh_flicker logs steps as lods swap (a coarse lod's upward faces lighter
	than a fine one's, 27 to 238 at the coarsest: one light a cell, its lit air's mean): a coarse cell's light from the
	air over its faces' own voxels, not its whole cell's; and play test the dark flicker flying (vulkan) after the fix
- grass shows overlapping copies, two lods at once (maybe rare): tst grass_overlap (vodes3/tst) sees no copies at the
	same position yet, compare by block cell next (an offset copy, i.e. another lod's scale)
	- wait this happens only when loading a new realm
	- the loading broke tilemap due to water
	- not occuring in new games, can ignore i think?
	- i think this can trigger still but its super rare, maybe race bug with lod changes
- Test disabling lods, option used by users
	- fix the no lods option and add test
- crashed with lighting turned off, test setting
- Flying in disabled chunk - disabled due to no voxels - causes player to be disabled
- Top of world bugs
	- add test for these, think this is old bug
	- blocks placed on top of world cause no face to show
- Lighting was broken - the inside of a house was mostly bright
    - needs: a real save copy (zox_tst_save=<realm folder>, from the play machine) and where the house is
    - then a tst load_light: load it, find the enclosed air in the house, compare to a sealed room's light
    - light is not saved, it is rebuilt on load (src/lights/lights3/sys: refresh, sunlight, editing, flood)
    - happens when loading game
    - the lighting issues in house is from lights issues (play test 2026-11-15, fourth)
        - tested with light gizmos
        - the lights in half the house is all bright, suggesting is generated before the house was placed
        - Or didnt regenerate after?
- columns left behind a moving streamer aren't removed: only the ones it reaches past the far lod are (corners),
  the one straight behind it stays (terrain_stream_system)

### Rendering

- debug label - the font will dissapear sometimes and reappear
	- Looks like a memory issue causing the mashes to dissapear? when streaming
- Cube mesh doesnt restore on alt tab - gpu restore issue?
    - tst gpu_restore (menu, dispose and restore with the gl context kept) restores it fine: android's lost context?
    - 2026-11-20: a restore missed the lines, particles and 2D square materials (globals), bone index buffers, the
      instance ubo and disabled (lod) meshes, all fixed; play test on android again
- FIX: Set CubeLines Faces based on VoxelSides thats generated, then make sure it Renders Over Top of the overlays - disabled depth
- Fix chunk bounds debug visuals - the lines debugger

### UI, editor and input

- mouse now doesnt go over hte shared player canvas, make mouse on a seperate canvas over others
- alt tabbing enough, input stops working when you get back
	- particularly mouse raycasting
- release builds have a ton of debug uis in them
	- just finish the terminal ui
	- it shoud have input field and log lines
	- do a help and have all the ui stuff there, or /testui gizmos etc
- Crosshair will flicker siize too fast
    - give crossbar more natural animations when you see npc
    - seperate animation for the terrain or air
- Third Person Camera a bit buggy
    - rework this mode
    - make camera follow more naturally behind player
    - fix any edge cases with fps to third person modes so game feels same
- scrollbar broken on hierarchy in editor
- hierarchy scrollbar goes into header
- text in buttons on inspector go outside the layoutsize
    - make the scrollrect just have horizontal scroll too like normal scroll areas
    - only when size exceeds
    - so make inspector/hierarchy buttons resize with text
- Gamepad navigation faulty neighbors
    - Implement position checking for any interactable items in canvas tree
- Virtual list: respawned slots (ListVisible changed, i.e. a dock resize) show empty for a frame before they are
  bound; spawn them hidden until their first fill

### Memory and shutdown

- Big Terrain Disposal Bug
	- set render distance to 32
	- terrain very big, and delete, it causes it to hang
	- actually it did end up working
	- also deleting while its spawning, causes crash
	- I think we can just add a destroy tag, and then move destroy to another phase initialization issue
- Bug: Realm Generation: Memory leak somewhere, breaks during VoxGenerationSystem - color spawning - test with valgrind on x86 later
- Loops endless - when exiting game now
	- can test by spawning/destroying terrain in main menu
	- i disabled mesh, vodes, npcs, lights, still stuck on dispose terrain
	- I disabled chunks.. its tunks or regions
	- by Elimination, we find its hashmap disposal hanging
	- Maybe we just build spinlock into the octree types root, would be a massive refactor tho
- Memory: ~6mb still lost a test run (AddressSanitizer, build.sh --debug --memory: finalize_arrayd float3/float2/int
  from other mesh builders, TextureData resizes, wav data)
- Heap grows ~22mb a game ended and started again (tst end_game_cleanup), entities, gpu buffers, textures and
  tables don't: trace allocations (glibc mtrace, or a flecs os api malloc hook) to tell a leak from flecs pools
	- check if flecs can own our mesh data (vertices, indices, colors, uvs are malloc'd arrays in components):
	  flecs allocators or sparse/vector components with hooks, it might fix the heap growth and frees on delete

### Gameplay and physics

- save a bed's respawn point (HomePosition on the player, lost on load)
- door open animation swings through nearby blocks
- tentacles shouldnt pierce through terrain lol
- Fix / test unstuck system and test it with no clip
	- like if we teleported into ground
- Fix flickering issue of raycast
	- also seen: a ray shooting past the first block of a chunk, around the first chunk (old bug list)
	- maybe we should use a fixed rotation integral
- cant hear footsteps well unless very loud, maybe balance is off
	- can turn down the music a little
- When place last block, dont release arm raise until after animation is done
- Check body slot type before placing body items
	- can we place a hand in arm slot?
- Check when spawning if we are inside blocks
- Raycast x 4, for player, and compare results
	- so we dont get shuffling between cubes when camera shakes
	- like squarecast
- Make raycast from fixed position, not off moving head
- item ++ shhould occur after it reaches you (the world item)
- collider to use mini voxels when rotating too there
- Long pause breaks physics - test big frame times

### Generation and towns

- we should lower houses anyway so theyre on ground, but still be good to fix this
- Seeds: one seed should always make the same world
	- done (594b25b10): rand has a state each thread (zox_rand, zox_srand), so block models seeding and drawing
	  on workers no longer change each other (one seed made two worlds, tst screenshot alternated)
	- left: what generates from zox_rand without zox_srand first takes the thread's last state, so depends on
	  which thread and what ran before: find the world's generators that don't seed (towns, npcs, items, vegetation,
	  dungeons, names) and seed each from the realm's seed and its position or id
	- gameplay rand (ai, drops, particles, sounds) can stay unseeded
	- a test: two runs of one seed, the realm's block colours, town positions and first npcs compared (seed_world)
- town_homes: a door now and then has no town road with the curved walls (a door near the wall, lines out of it
  leave the curve), to look into
- home_foundations since the curved walls, 1 run in 4: once [59] columns of a home's room filled, once [2] steps
  taller than a block (a home near the curve: its wall's band or a road's ground?), to look into

### XR

- XR on vulkan (--xr --vulkan, openxr/vulkan.c) is untested in a headset: check the eyes draw upright, both eyes,
	and the [XR] fps log against the gl es build (2026-11-21)
- XR lag, what's left (the frame's start and the hands' timing are fixed, see done.md): needs a headset to confirm;
	if it's still laggy, read the headset's frame timing log ([XR] fps, openxr/render.c)
- XR lean feels 2-3 times larger than real life (play test, on the build that slid the whole body): tst xr_body has
	it 1:1 scaled at 72 fps, the body now leans its spine first (xr_lean_angle_max); check again in the headset

### Platforms

- Steam Deck controller (from the old bug list, unchecked since): R3 acts as start, the analogue triggers (RT, LT)
  don't work as buttons

- alt tab on windows, mouse lock stays locked
- windowed mode, window decor is missing
	- on khadas edge?
- Web:
	- npcs missing
	- Dev version stuck on load game (-O0 and verbose logs, too slow in a browser): bsh/web.sh --release --logs
	  logs from a release build meanwhile
- Android:
	- Touch UI not showing up in game
		- Fix touchscreen touch ui [player_state_touch_ui]
		- device mode not set if not spawn
	- NOTE: Zoxel android release working now, was issue  with no safety checks Crash
- Linux (Khadas):
	- Decor (SDL window edge) missing on khadas - try compile sdl together?
		- test sdl window
		- test wayland window

### Zixel

- Restore material2 when restoring gpu resources
- Fix 2D grid
