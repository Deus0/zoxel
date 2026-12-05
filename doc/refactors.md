# Refactors
Code to restructure, cleanup and optimizations. New features are in [todo.md](todo.md), bugs in
[bugs.md](bugs.md). Done items move to [done.md](done.md).

**Contents:**
- [Larger refactors](#larger-refactors)
- [Engine-wide](#engine-wide)
- [By module](#by-module): [Sounds and Music](#sounds-and-music), [Terrain and Chunks](#terrain-and-chunks), [Generation, Biomes and Regions](#generation-biomes-and-regions), [Blocks](#blocks), [Models and Vox](#models-and-vox), [Characters and Npcs](#characters-and-npcs), [Bodies and Animations](#bodies-and-animations), [Combat, Skills and Stats](#combat-skills-and-stats), [Items and Placing](#items-and-placing), [Quests and Dialogue](#quests-and-dialogue), [UI and Huds](#ui-and-huds), [Map](#map), [Rendering, Lights and Cameras](#rendering-lights-and-cameras), [Gizmos, Debug and Tools](#gizmos-debug-and-tools), [Editor](#editor), [Saves, Realms and Game States](#saves-realms-and-game-states), [XR](#xr), [Tests](#tests)
- [Optimizations](#optimizations)

## Larger refactors
The bigger, current ones, with the most detail.

- Split block_damage_queue_system's health/edit work from its sounds, popups and crack effects; terrain damage should be
  testable with a block manager and chunk alone, without realm-stat or presentation setup
- Move damage_terrain_block's queue entry point beside the terrain damage system that consumes it (skills currently
  owns the entry point, vodes3 the application), so terrain edits don't depend on combat skills
- Share the tests' cpu/gpu drawn-face readback and voxel-face lookup rather than each test reimplementing vertex
  strides, packed directions and gpu command reads
- Block activations (doors opened and shut, gravity cubes switched) on a queue like block edits (VoxelNodeQueue)
	- now terrain_set_active sets ActiveOctree straight (items/fun/multi_block.c), so chunks3/net can't see them to
	  share with a room: queued with an origin (zox_voxel_origin_*), its net code shares them as it does edits
- refactor generation to use nodegraphs
	- textures
	- block vox models
	- flesh out node processes to have more functions, using observers and nodes
	- write more tests to maintain this
- Move blocks from biome spawning back to realm
	- we need rules that make each biome feel unique still
	- we also still need variety of blocks to feel abundance
- merge mesh building code from colored voxes and terrain vox
	- uv placement would be a seperate system
- refactor rest of byte / state components into using tags, if can be reduced
- Remove the `extern` uses (~200 `extern` declarations in src and gam): a module calling a later module's function
  through an `extern` means the code is in the wrong module or the wrong order. Move each function to the module
  that owns it (or the call to a later module, an observer there), so the include order (src/modules.c, each _.c)
  is enough and no `extern` is needed
- Prefab events to observers (the user, 2026-11-27): `InitializeEvent` (a listener list of function pointers on
  prefab_app, `zoxc_listener`, src/_/com) has 17 users, mostly settings spawning (`add_to_InitializeEvent`). Each
  becomes an observer in its module (on the app's Initialize), and the listener component goes
- The gles2 build (`zox_gles2`, opengl/_.c): nothing builds it (the makefile's run-gles2 needs a build-gles2 that's
  gone), and it has no uniform blocks, so every 3D shader's view block (res/shaders/view.glsl) breaks it. Remove it
  and its `zox_disable_ubos` / `zox_disable_instancing` branches, or bring it back with a fallback
- Lit meshes' sun is three globals (`render_sun_direction`, `render_sun_light`, `render_ambient_light`,
  src/rendering/set/light.c) set as uniforms in vox_render.c for colored3D_lit: make it a light source entity (the
  realm's `Sun`, day and night), read through the camera's view block, and the globals go; tst lit sets its own sun
- Clean up the module organization: features in the module that owns them (doc/engine/architecture.md "Code goes
  where it belongs"), folders as the coding standards lay out (com, pre, ins, fun, eve, sys, tst), no reaching into
  another module's includes for load order
- Poly terrain chunks: the island in tiles, each its own mesh, culled and later lodded, so maps can grow past 512m;
  gpu meshing after, if building them shows in a profile (doc/plans/poly_terrains.md, Later)
- Physics adds forces, never sets velocity or rotation (doc/tech/physics.md, the rule, 2026-11-28):
  - mouse look by torque: the option is in (setting "Physics Turn", tst physics_turn), the user to play test it
- Third person camera orbits more naturally (the user, 2026-11-28), as Mario Odyssey's: it swings round behind the
  character as it runs (lazily, not snapped), the stick or mouse takes over at once and keeps the view where it was
  left, it leans ahead of a turn and pulls in out of walls; now it orbits only by the mouse (controllers3/sys/orbit.c)
- Movement inputs apart from the move system: players' devices and npc ai write one move input on a character, one
  system moves them all by the same rules; tests read no real devices and set that input. Discuss first
  (doc/plans/poly_terrains.md, Later)
- A player's canvases (CanvasLink is many since 2026-11-20: its own, and while paused the shared one, huds
  pause_canvas.c): ~90 places take `zox_get_link(player, CanvasLink)` as "its canvas", flecs keeps no order for
  the targets; a helper (the canvas whose PlayerLink is the player) swapped in as files are touched. Input already
  walks all of them (ui navigation begin.c, interaction raycast.c); tst coop_pause checks the first is its own paused
- Activated block states (a door open, later redstone power) to an activation octree a chunk, out of BlockDatas,
  which keeps data that doesn't change (directions, filler offsets): doc/tech/blocks.md "Planned"
- Body parts by entities, not SlotType ids: realm parts found by find_slot_type, gear is by tag now (Hat, Shirt),
  and character_body_spawn_system's slot tree as data (parent, anchor, offset, part) walked once (doc/tech/body_equips.md)
- GenerateModel (still a byte, models/generation) and the other byte states to tag events, so their systems idle
  when nothing's generating
- Text as ascii, not our custom glyph indexes, so strings and text data mix easily
- Merge the voxel mesh builders (colored voxes and terrain): one side octree build, one face build, uvs and ao each
  a pass of their own (the Big one under Models and Vox)
- Greedy meshing for terrain (vox models done 2026-11-26, doc/plans/chunks_refactor.md phase 5): a big task, steps 5
  in [tech/chunks3.md](tech/chunks3.md) (Greedy meshing): textures repeating inside a merged quad (a tile's uv by
  fract, or a texture array), then lights (bake a face's 4 corner lights into its key, or relight by position), both
  meshers (cpu grid, gpu); measure perf_terrain, dig_light, lod_light_flash
- Block voxes from models into blocks: a block links its model and is tagged, no models module code needed
- Tooltip systems: a deselect closes by an observer (Deselect); the select stays a system, as an observer on Select a
  fast flick lost the last icon's text (tst tooltip_flick); tooltip_deselect_system is the flick's safety net
- Locks on every VoxelNode setter and getter
- The shaders and element render system reworked
- Block model spawning out of the block_vox_meta functions (and their structs)
- The pickup collider a child entity of the player
- Key events out of the test functions, onto a key listener component
- Generate states named alike: GenerateChunk and GenerateModel to Generate, Generating..
- Chunk datas self contained: their own max depth, not the terrain's TerrainDepth
- System timings off the system entities: a profile entity (a dataset) holding them

### Tools out of the test harness (2026-11-22)

- Move the looking tools into bsh/tools (doc/engine/tools.md): body, poses, ik_poses, walk, punch, model, gpu_lights,
  gpu_mesh, compare_backends, compare_meshing, sample_report, code_stats. Those that run a `*_views` test become a
  game flag doing the job and quitting (as `--maps`, towns/dbg/maps_dump.c), the test then calls the same functions
  and checks what they make (the views a test checks stay tests, the ones only looked at become tools)
- A blocks tool (bsh/tools/blocks.sh, doc/engine/tools.md): every block's baked faces into tst/blocks/, and a scene of
  the placed model blocks (grass, flowers, doors) several times each, to see their variations

### The mouse turns the head, the camera rides it (2026-11-22)

- the look's pitch is the first person camera's own turn on the head: the head bone stays straight ahead, so other
  players see every player's head looking straight ahead (multiplayer), and what reads the look (the guard's swing,
  the body's lean, the dialogue aim) finds the camera first
- the mouse pitches the head (head_look_system's ahead), the camera on it at the eyes: the look is the character's
  state, free roam keeps it with no copy (LookHeld, LookHeldEye and first_person_look go), the lean's head turn and
  the dialogue's aim are turns of the one head
- check: the camera's height and looking down into the body (head_camera_offset turns with the head about the
  neck), tests pitching the camera (guard_pitch, free_roam_pose, dialogue_aim) pitch the head

### Tests in their own place (2026-11-22)

- tests that span modules sit where the build order lets them, not with what they test: find them a module after
  the ones they use (a tst module last in the build)
  - actions/tst/mirror_hat.c: the mirror (huds) following the body (equipment), huds builds before equipment
  - vodes/doors/tst/door_sky.c and door_light.c use terrain/tst/glow_relight.c's room helpers
  - door_light, door_sky and glow_relight to an air chunk (terrain/tst/air_chunk.c, as door_load): no player, a
    few seconds less each
  - items/tst/all.c, the all items cheat, lives in tests: a debug tool, tools out of the test harness
- lod_flyby (terrain/tst/lod_flyby.c, bash bsh/tools/flyby.sh), unfinished (2026-11-23): a camera flying the terrain,
  recorded (flyby.gif), each frame's blinks and light pops against the 2 before, its worst frames as pngs
  - works: no player or menu (zox_tst_world_setup), its own camera a streamer (only a streaming camera culls chunks),
    its local transform set too (set alone, Position3D stayed at the origin), the game's --far 16
  - to do: its height over the land (zox_tst_flyby_ground) looked under it, check a frame; ~0.5 fps on lavapipe (the
    pixel checks a frame and the gif): try --gpu, fewer checks; then thresholds for its blinks and pops, a check on them
  - perf_terrain has the same culling problem: its viewport camera isn't a streamer, so the menu's camera culls chunks

## Engine-wide

### Engine

- Events: StreamEndEvent (and other function events) to observers
- A features.md listing every feature by module, and what's missing against other game engines
- Thread safety (doc/engine/thread_safety.md, tst pipeline_syncs):
	- 10 merges (from 19), under 10: the transform chain is 5, billboards could rotate inside the hierarchy walk
	- stream_npcs segfaulted once in a full suite run (before the octree barrier), watch for it
- BlocksDirty not a state component
- A window's title as data, its header spawned by a system: spawning only sets data, the header code apart
- No restore or dispose systems: queries in the gpu restore and dispose functions (systems cache their results a
  frame)
- Listeners for several events: the game's state changes (modules add to prefab_game's listener), options; could
  replace many systems
- Queue delays by time, not frames
- Cleaner build system logs
- An import call for the import workflow
- Fewer VoxLink uses where the chunk, tunk or region is a parent
- More component checks (zox_has, safety checks), caught while testing

### Module split (engine refactor)

- Move `src/_/settings` to a top-level `src/settings` module after Core's args and before Apps. Settings owns its
  components, change helpers and file IO; each feature module still owns its settings and apply observers. Do this as
  a separate boundary change, not mixed into a persistence fix.

1. Write `bsh/tools/module_deps.sh` to trace dependencies between modules and generate `src/modules.c`. Show the symbol and source location behind each edge so backward references and cycles can be reviewed. Generate a stable include order, preserve current startup registration, and check that a second run produces the same file.
   - The first pass reports source-level candidates. Run `bash bsh/tools/module_deps.sh --module _` to review the foundation. Regenerate with `--write`. GCC probes each discovered module against the foundation and successive groups of compilable modules. Flecs imports follow that order subject to registration dependencies. Use `--check` to detect drift.
2. Compile the foundation (`src/_/_.c`) as the first separate object. Expose shared declarations in `src/_/_.h` and keep definitions, including private debug state and shared Flecs IDs, in their owning module. Keep the remaining modules together in `main.c`. Cache objects per build configuration and track included files so public header changes rebuild every consumer. Time the same focused test through `bsh/tst.sh` before and after the split. Verify that a private foundation edit rebuilds only its object and relinks, and that a repeat with no edits skips compilation.

   - Started with one object each for core and transforms, containing their extracted component IDs and the IDs owned by their submodules. `bash bsh/build_headers.sh` generates an owned `_.h` for each from its component ID source. Continue extracting functions and types at these boundaries. When a submodule becomes optional, use the same selection for compilation and Flecs registration.
3. Remove the base-build Python dependency added for the interface generators. Keep it packaged for now so CI works, then replace `component_interface.py` and `module_deps.py` with shell or C tooling

The [modularity plan](plans/modularity.md) covers build baselines, the Flecs macro changes and the later module-by-module rollout.

### States, events and tags

**Frame based waits to events** (exact, predictable, faster tests):
- tests wait a fixed number of frames, or guess when things finish, instead of a done signal (Initialize removed,
  Generating gone)
- delay events: item icons baked one second after, a menu opened a frame later (delay_event(..., 0.01)), quest
  nodes ending after 0.05 seconds; observers and events instead

States, events and tags, by doc/tech/states.md (nf tags and observers for events, systems for heavy work, fewer tags;
profile each, systems and observers counted together):
- texts' dirty: keep the core Dirty / Update (doc/done/core_dirty.md option 1) until texts show in a profile's
  "moved most", then their own pair and a non fragmenting core Dirty (option 2)
- the game and player states together (GameStateDirty, PlayerStateDirty: a 3 frame machine, tags made the game clean
  up before the players saw the end): tag states (Paused, Playing..) with observers, the guard as its own step
- the action timers (ActivateBegin, WarmupState, Activate, CooldownState, TriggerActionA/B/E, ActiveActionDirty):
  are they steps, or tags with times
- Select's pair (tooltip_select_system needs a system tag) and Begin / End / Exit (model node systems, heavy): keep,
  or one fragmenting tag removed by a phase end system
- a grid laid out again when its elements change (only at spawn now)
- the bulk byte states (StreamDirty, StreamDirty2, NpcSpawnZoneDirty, LightOctreeDirty, RenderDepthDirty,
  RenderDistanceDirty): leave, unless a profile shows their increment systems
- dead commented systems: find and remove the rest (5 removed 2026-11-21)

- RenderDisabled a tag (Invisible), and one for not raycast or navigated to (DisableInteraction): it's a byte each
  draw reads; a window's tabs (ui/windows/ins/tabs.c) hide theirs with it for now

**Byte states to event tags** (the way: an event tag added and removed instead of a byte set, a system removing
it, an Update variant tag the update systems read as a [none] term)
- GenerateTexture (started, still a byte: GenerateTexture's zox_getv in lights3/sys/gpu_mesh.c); the Generate
  components (GenerateTexture, GenerateRealm, GenerateTunk) one core one, a GenerateProgress while it runs
- PlayerStateDirty, NpcSpawnZoneDirty, ActiveActionDirty, StreamDirty, RenderDepthDirty (set per system, not a
  zoxc_state, for terrain chunks too), ChunkLodDirty, RenderDistanceDirty, GlyphSpawnedDirty, ListPositionDirty
- MeshDirty a tag; BuildMesh a tag, BuildSkeletonMesh after it
- A generic Dirty tag, used by stats
- Initialize a non fragmenting tag, removed at the frame's end
- Properties too: RenderDisabled, BlocksSpawned, ZeviceDisabled

**Reactions to events, not systems**
- Tooltips: events, not systems (an event holding several functions)
- Settings spawning: InitializeEvent on the app (see Prefab events to observers above)
- Sounds: pickup_sound_system, land_sound_system
- Input actions: the pause key (player_pause_system)
- FindNeighbors triggered on spawning, for neighbours already there
- No state systems: event components with listeners

### Links and structs

**Remove old links**
	- BlockLinks (lookup table, voxel value - 1 is the index)
	- BiomeLinks (lookup table, biome id is the index)
	- Still zoxc_entity, need a decision:
		- Target, ActiveAction, Clicker, ClickingEntity, WindowToTop, GlyphPrefab
		- not links: ComponentTarget, TaskbarWindowID (component ids), EventInput/2 (event payloads), DungeonWallType
	- Indexed arrays (order matters, not links): ModelLods, Chunk3Stack, ChunkNeighbors, Chunk2Neighbors, CombineList
	- ChunkEntities (reverse of ChunkLink, could become links)
	- Children + ParentLink (old hierarchy, move to ChildOf)

	- StatLinks (stats/fun/label.c still takes it): children and queries instead

**Remove old structs**
	- LayoutParentData
	- ElementSpawnData

**Voxel Links Side Table**
- VoxelNode reuses `ptr` for children or an OctreeLink (type 255), so every octree function must check the node type (`octree_children` helper)
- Idea: move links out of the octree into a per chunk table keyed by position + depth, then `ptr` always means children and every octree function is generic
- VoxelNode could drop its `type` byte (stays 16 bytes from alignment anyway)
- Cost: a table lookup to get a voxel's entity, instead of the octree walk
- History: links used a table before and were moved into the octree, as the table had speed issues. Benchmark (stress test) before trying again

### Cleanup

- Settings and tuning values as entities, not c globals (2026-11-27): i.e. the sun's defaults (sun_day_length,
  sky_night_tint in src/sky/fun/sun.c) and the render_ globals. The old ecs kept settings in global entities; Unity
  has better helpers (ScriptableObjects, singletons). Needs thought: how a system finds them (a singleton
  component, a link from the realm or app), how they're edited and saved, and what stays a plain const
- Settings in set/_.c folders and files everywhere, faster to find and test
- Folders under src/_ with few functions folded into src/_/fun/<name>.c
- Prefabs spawn their children too
- The import modules in a module of their own, built only for the engine's workflow (another define)
- The games (zoxel, zixel..) a git project of their own, apart from the engine?
- No flecs hooks: everything in flecs pipelines, observers for reactions, so it's consistent and easier to debug
- Cameras: a child stream point attached to them, not extended cameras
- Maths: quaternion_normalized sets w to 0 (unused, remove it)

**Modules and names**
- SDL a module again, adding onto the App prefab and its events, so glut or others are easier (sdl, glut, glfw and
  headless wrapped, maybe in core)
- Rename Cubes to Geometry; Rendering's mesh parts to Geometry too
- Bodies and Equipment as Parts, with tags
- The Texture tag from rendering to textures: gpu code wrapped in graphics, textures done before rendering
- LayoutSize renamed PixelSize, with ScreenSize, in core (generic)
- ui grids named ui_grid (the datagrid uis: items, skills, crafting menus)

**Links over components**
- Links between entities as pairs, not components
- ChunkEntities as links
- Zevices: their parent, not DeviceLink
- Camera datas gone (main_cameras, ui_cameras)
- A finger entity spawned while a finger is down, not set

**Spawning**
- Settings spawning: back to hooks, or observers (Prefab events to observers above)
- Vodes' spawn code cleaned up; no struct in spawn_block_vox_meta
- No user macros for user data: reuse their prefabs and add tags; spawn_window, spawn_user_grid in those uis
- Sand, wood and stone into biome blocks

**Timing and order**
- No random delays: timed state changes instead
- Terrain loading and finishing overseen by the game state, not player events
- List uis repositioned in a system when their children change

**Other**
- Damage out of the melee system, a DamageQueue on the terrain chunk (see the block damage items above)
- Raycasts compared by priority: solid blocks, characters, then non solid blocks (grass)
- Shape type and centring part of painting: the fill system with a different byte for checks
- Model lods as one model, a mesh per lod
- Nodegraphs linked from the realm (NodegraphLinks); soil and blocks' models and textures from nodegraphs
- Docker libraries apart from the regular ones (a docker flag in build.sh for docker.sh, its own libs folder)

**transforms2**
- A matrix path for entities with `Position2`, `Rotation2` and `Scale2`. Keep `DisableTransform` filtering and let
  `Scale2` take precedence when both scale components are present.
- Extend `transform2_matrices` with a rotated, nonuniformly scaled entity and verify its matrix against a known point.

## By module

### Sounds and Music

- Lag spikes (up to 96ms): sound generation, a whole sound in one frame when it spawns
	- measured (debug): a 1.3s choir note 290-670ms, a 2.8s cello note 60-100ms, choir 330ms per second of sound
	- music pads and jingles play choir and cello notes, the spikes
	- still slowest (debug, a second of sound): unique 29ms, flute 27ms, harp 24ms, soft piano 17ms
	- 2. cached instrument tables: generate base waveforms once, reuse them, add noise, breath and vibrato
	  in a pass while playing (see Sounds: optimization)
	- 3. long notes generated over a few frames, the start first
	- tst: every instrument generates a second of sound under a budget (sound_instruments logs timings)
- Sound generation's design (fixes the lag spikes above):
	- base instrument waveforms (sin tables, harmonics) generated once, on realm start, reused by every note
	- noise and modulation a processing pass while playing, in the mixer
	- instruments as entities: their settings and cached wavetables as components, notes link to them
	- sound_generate_system still costs too much

### Terrain and Chunks

- Flying's slowest frames now: new tables while streaming (16%), coloured chunk meshes (9%), tst perf_fly
- Streaming spawns chunks from the terrain, not the chunks; lods still set in chunk systems (multithreaded)
- No trigger system for lods: the stream systems update the neighbours of chunks that change (faces stay between
  lods sometimes)
- Terrain chunk refactor:
	- gpu spawning in the mesh initialize systems; the frustum counts sub meshes; a chunk's bounds apart from its mesh
	- systems: GenerateChunk, GenerateSides, generate mesh (children); new: chunk_mesh_spawn_system,
	  Chunk3MeshTrigger2System, Chunk3TexturedBuild2System, Chunk3Sides2System, chunk_mesh_slow2_system
	- next: sides a stage per material (Chunk3Material, a sub entity of Chunk3), a second block with a lava material
	  to test it
	- lod mesh entities, not one chunk mesh: switching lods fades the meshes in and out, a mesh enabled as it fades
	  in, disabled once faded out (todo.md, Terrain)
	- the vox test spawned without a renderer, a child renders it (the mesh builders refactored for it); a terrain
	  chunk the same, its systems fixed for it
	- meshes only spawn for chunks with visible faces (not air, materials a side > 0)
- Chunk processing: finer lods first; lower lods processed double, counted by points a depth
- Update groups: a chunk updating joins its neighbours' group if they have one, a push waits until the group's
  chunks are done, so updates go in groups without checking every chunk of the terrain
- A better slow chunk system: a queue on the terrain, chunks removed from it as they finish
- New chunks queued so they don't lag: the stream system only spawns them (~256 position checks a frame), tunk lod
  updates in other threads; only if still lagging with the new stream systems
- Chunk depth 5 at double scale (32x32x32)
- A block dictionary in chunk data (its block ids to the realm's), so saves stay right after the realm's blocks
  change; local chunk lookups for block indexes
- ChunkNeighborSystem: a new chunk added to its neighbours on init, found from the terrain's dictionary on spawn
- Colour uploads for chunk meshes back (MeshColorsDirty)
- DeactivateDelay on chunk meshes replaced by a system

### Generation, Biomes and Regions

- Consolidate structure placement in generation: trees (vegetation_draw_tree), town walls, homes, roads, dungeons
  each place a shape and clip it to the chunk drawing it, the same pattern written again each time: one way to
  place a structure (where, its seed, its bounds) and draw a chunk's part of it, with one across chunks test
- Tunk generation lags (height_map_system): lods for tunks (quadtrees), so far chunks get no maps
- Block generation lags on realm load (on the arm machine)

### Blocks

- Blocks onto the realm, biomes picking theirs by random rules (still variety in dirts and others); block
  spawning split into biomes and modules
- BlockLinks from the realm, not global voxel indexes
- spawn_block_vox_meta without structs, then the last spawn_block_vox calls gone
- Base blocks (stone, bricks, soil, sand) as blueprints (models/ins/block_blueprint.c, as the gravity cube)

### Models and Vox

- Block vox generation systems (i.e. bricks_model_generation_system) and models (soil, stone) as node graphs, so
  functions are reused
- One vox model with several renders under it: now 5 models spawn and regenerate every time; a model's meshes
  as children (the vox colour builder using the parent), all its chunk meshes generated from it
- The Big one: vox and terrain share the ChunkSides code: vox meshes built outside the vox, uvs apart from faces so
  both build meshes the same way (uvs added for the textured one)
- MeshDirty as a bitfield per data (mesh, uvs, colours..), kept by the systems uploading each, centralized in
  rendering so the work isn't repeated
- Multi chunk characters, their updates lag (see todo.md Future, Multi Chunk Models): max depth 4-5 for build times
- Model nodes: one observer on Begin calling the node's function by its NodeType (a table), in place of a system or
  observer a node type each that all check every node (sys/fill.c, colors.c, size.c, eve/mutate.c, traces.c)

**Nodes**
- The colour node: hsv limits (like the size node's), and a reference name the fill node uses instead of set
  values

### Characters and Npcs

- Npc spawning: faster, and closer to the player (fewer npcs for now)
- Characters: the vox model and mesh as children, not on the character
- GenerateCharacter states as a byte
- Characters loaded by a system with a load state; streaming apart from character positioning
- A CombatState on characters

### Bodies and Animations

- Tweens: an AnimationEndEvent (a function, like StreamEndEvent) called when one ends, AnimationDeletesTarget becomes
  one handler of it (ui_pop_out passes a delete), anything can react to an animation finishing
- ChunkSize as a byte3

### Combat, Skills and Stats

- Damage system refactor: more streamlined (one path from a hit to its damage, its sounds, its effects), with a stress
  test for big npc battles (many npcs fighting at once: damage events, frame time, nothing lost or doubled); the
  punch only one way damage is added

### Items and Placing

- The craft ui as the normal item ui, no crafting user reference
- Item drops from terrain in the same pipeline as the others (fewer sync points)
- OverlapEvent to an Overlapped state, with a system in items

### Quests and Dialogue

- Dialogue spawned with each character type, in the realm's character spawning (one place)

### UI and Huds

- disabled elements as one reusable state: ClickDisabled blocks clicks but has no look; the grey is picked only as a
  list toggle spawns (SpawnListElement.disabled, i.e. an unsupported setting), never updated after, and sliders,
  buttons and icons can't be disabled. An observer on ClickDisabled greying any element's fill and font (and back)
  would make it the one switch (ask first: how elements get their colours)
- Layout positions recursive, so a layout updates in one frame
- Every ui shader using transforms, as the render texture does
- Uis centralized: now spread through state events (the screen fader is in 3)
- The taskbar as entities, the mirror ui's button there (easier to add)

### Map

- Maps laid out as a grid, not positioned by hand
- The camera's Z flipped, the maps ui's flip hacks gone

### Rendering, Lights and Cameras

- Plain gl buffers still kept in globals, remade by gpu_restore hooks: the line instance buffers (lines3), particle
  instance buffers (particles3), the 2D textured square mesh (rendering2); could be mesh entities
- grass meshes: a tall grass block is 18k triangles at full detail (tst vox_instances_stress --gpu --release logs
  it), each stalk voxel its own shade so no faces merge; one colour a stalk would let its sides merge into a few
  quads (asked the user first: it changes the grass's look); greedy meshing plan: doc/tech/chunks3.md
- Cube lines (cube_line_render_system) and quad lines still draw an entity at a time: instance them too (gizmos)
- MeshColorsDirty checked as MeshReady is (a MeshColorsReady), fixed in light3_build_system
- Texture generation by node graph and node process
- The camera's transform worked out before it's uploaded, not in the vertex shader
- Line instancing (easier light tests too)
- Mega chunks again: 4x4 chunks culled first by the frustum and bounds (a quicker sweep)
- Rendering in the rendering module: particles, bones, chunks (linking their material)
- Destruction hooks (MeshGPULink..) as observers, not destructors
- The icons converted to bmp
- Culling by raycasts against the terrain: chunks hidden behind mountains

### Gizmos, Debug and Tools

- Refactor Manual Tests into app-owned ECS definitions with explicit actions for engine state changes.
- Refactor Cheats into app-owned ECS definitions with player and realm prerequisites.
- Debug options moved into gizmos: transparent meshes, render bones, paint bone weights (paint_weights), disable
  npcs
- DoubleDataMax (system timings) on its own entity, with a system link

### Editor

- Virtual list scrollbar drag: one walk (it counts the rows in one pass, then walks to the page)
- Game level build defaults: a game sets its own (zedit keeps logs and entity names in release: its hierarchy and
  inspector show #ids without them), then bsh/zedit.sh goes; zedit
  logs "Game has no skybox" at boot (an editor without a sky: not an error)
- Shared ui textures: spawn_image clones its texture per image (clone_texture_data), so every fold arrow, icon and
  item image uploads its own copy. Let images link one texture instead (MeshTextureLink to a source with the
  TextureGPULink), without a per element lookup every frame in element_render_system. Measure gpu buffers and
  frame time before and after, test it (icons, items, fold arrows)

### Saves, Realms and Game States

- Transforms saved by states; options saved to disk from a system when they change
- Player states: disables instead
- Game states: one state machine for games, controlling all players centrally; GameStateTarget gone; modules
  hooked in by a listener event
- Realm macros gone, systems by state instead (RealmItemsSpawnSystem..; clear can stay a macro)
- Realms by node graph
- Files loaded on boot, not per realm
- Realm links components gone, children instead

### XR

- Get a stable 11.1ms worst streaming frame for Quest 90, at near 4 / far 16 without reducing detail. The desktop
  proxy's baseline worst frame was 19.3ms: 12.4ms systems including gaps, 5.9ms Flecs merges and 0.2ms remaining work.
  Within systems: GPU grids 3.2ms, GPU upload/dispatch 1.3ms, light flooding 1.2ms, and other systems/gaps 6.7ms (the
  largest gap, 2.6ms, is included, not extra). The merge had 2,095 adds, 570 removes, 94 sets and 16 new tables, mostly
  BuildMesh/MeshDirty; observer time is already included in merges and worker spans can overlap. Target the combined
  other-system/gap and merge costs, not GPU grids alone. See doc/tech/experiments.md for rejected approaches.
	- the Edge2 headless proxy (2026-12-04, doc/engine/metrics.md): slow frames are many budgeted systems spending
	  at once (budgets are per system and thread, nothing bounds their sum) plus BuildMesh merge bursts; a fixed frame
	  deadline starved loading, skipping the lod start neighbour rebuild settled steps 34% faster with half the frames
	  over 11.1ms but drew hidden faces and seams (doc/tech/experiments.md)
	- done 2026-12-04: the first-reveal hidden faces fixed (border heal), the lod start rebuild gone: 45% fewer
	  frames over 11.1ms on the Edge2 proxy, P99 and the worst frame not lower yet (doc/done.md)
	- next: a deadline that scales
	  with the device (a share of each budget always spent); fewer root visits in the transition scheduler (~40 per
	  commit, each re-collecting its group and re-reading six voxel faces, ~92 border invariance reads a commit); the
	  ownership check (`chunk_transition_owns`, six neighbours of every swapping chunk every frame) is most of the
	  transition queue's ~1ms a frame, not its walk over the terrain's chunks
- The body following the head (`xr_body_turn_by`) by a torque, not setting its rotation (doc/tech/physics.md), keeping
  the view still (`xr_body_room_turn`)
- 2 XR eye entities as cameras, with XRRender systems
- UI consolidation (2D and 3D from the same code, doc/tech/uis.md), each removing a 3D-only copy:
	3. one "under the selected ui" tooltip rule: tooltip3_follow_system (3D) and tooltip_navigated_system (2D)
	- check the size after each: bash bsh/tst.sh code_stats (baseline doc/data/code_stats.txt)

### Tests

- Shorter test times: the slowest first, the void or few entities; the latest results kept in doc/results.md to
  compare
- Test realm: tests make their own data, not the game's (doc/coding_standards.md)
	- a realm of a few hand made blocks (bricks, one plant) and one npc kind, no generation stages: the player's
		character spawned on the test level (_/tst zox_tst_level_setup) still waits ~12s on the game's realm
		generation (biomes, models, items, characters, quests, music; gam/zoxel/sys)
	- terrain_collisions builds its realm by hand already; player tests need autostart's new game to take it
	- then npc_glance and the npc tests spawn the test's own npc, not the realm's generated humanoid
- Void tests (2026-11-22): tests that don't need terrain run with the player's character in the void
	(zox_tst_void_setup, controllers/tst/void_player.c: no game or terrain, the body alone): held_view, guard_pitch and
	free_roam_pose do; move the others that only pose or animate the body, hold items or open uis
	(i.e. arm_reach, eat_swing, held_item, held_block, bone_rebuild, head_camera, the ui and stats tests) to save
	their wait on the terrain
- More tests on the test level (zox_tst_level_setup: flat, one chunk far, no towns, plants, block voxes or
	streamed npcs), or no game at all: npc_attacks, the furniture tests (a ray from a fixed point, not the
	player's), head_camera, the quest and stats ui tests
	- on it now: npc_glance, npc_attacks, npc_leash, head_camera, pickup_pop, the quest, stats and held item tests,
		clothes, bone_rebuild, gizmo_owner, player_respawn
	- not yet: block_vox_hits and furniture_rotation (they want block voxes), quest_dialogue (the app closed)
- tst body_views (src/equipment/tst/body_views.c, a character in the void, bash bsh/body.sh): any character kind
  (zox_tst_model=<name>); for debugging animations: walk, swing, raise an arm, a screenshot a few frames apart (a
  strip per view)
- Faster quest tests: few entities, the realm's children spawned by hand, a world of their own

## Optimizations
Performance work: measured first, compared after.

- the 780M runs zoxel at its lowest clock (800MHz) on auto power management: perf_idle 197 fps, 389 when something
  raised it (doc/plans/outlines.md, Perf). Find why the driver doesn't clock up (the frame waits on a sync? too little
  gpu work a frame?), it halves the frame rate and the lows
- Steady 120 fps (8.3ms a frame), streaming too (vr): tst perf_terrain, its stream's frames over 8.3ms and profile
	- far 32 (2026-11-21): ~75 to 80 of ~1000 stream frames over 8.3ms, 10 to 11.5ms each: ~6ms of many small
	  systems and a ~2.5 to 3ms merge (that frame's table changes), no one system spiking (the stream sweep was 6.6ms,
	  spread over frames now)
	- consolidate chunk dirty states into a DirtyState (byte bitmask, core): RenderDepthDirty, RenderDistanceDirty,
	  LightOctreeDirty, NpcSpawnZoneDirty, 2 bits each (trigger, active, end); present only while a bit's on, so their
	  increment systems (~0.4ms a frame over every chunk) and readers only see dirty chunks, removed when all are off;
	  more than 8 bits: a 16 bit DirtyState2. Setters from worker threads add a non fragmenting event tag, an observer
	  ORs it in at the merge (two threads setting different bits in one byte lose one). Profile before and after
	- then the build chain's tags (BuildChunkSides, BuildMesh, MeshDirty, ChunkLodDirty, ChunkUpdate, FindNeighbors):
	  400 to 600 table moves a frame, most of the ~0.85ms merges and ~0.35ms observers an average frame

### More

- Atomic LOD border revisions (doc/tech/voxel_meshing.md, doc/engine/metrics.md): far 24 on the 780M now meets 3ms
  worst transition (2.1/2.3ms), with 138,678/138,729 `BuildMesh` additions against non-atomic's 134,821 and mean settle
  1.776/1.785s against 1.611s. `stream_seams` passes all four CPU/GPU and OpenGL/Vulkan combinations.
  - Initial load is still 10.197/10.339s against the control's 4.061s: profile first reveal and reduce that remaining
    work without weakening atomic borders. Worst whole frames are 24.06/24.28ms against 18.41ms; stable 144fps is not
    achieved. Compare every change with non-atomic at the same seed, backend and settings, not averages alone.
  - Shared outliers do not belong to atomic scheduling: app_gpu_end 55.1/57.5ms, region towns 16.3/15.9ms and gpu
    meshing 9.0/10.0ms. Profile for attribution, use unprofiled runs for comparisons.
  - Android Vulkan still needs an on-device check. No device is attached over adb; a local Waydroid route must prove
    Android Vulkan support rather than software GLES, or use the localsend/nightly device loop.
- Beds and doors (two blocks a side, 64 voxels, a depth more than a block): their first mesh build made frames a
  second long in a debug software test (tst block_vox_hits, 2026-11-16, npcs held 8 physics frames took 8s). Measure
  in release on the gpu (perf_fly near placed beds); if it spikes there, build their lods off the main thread or
  once a realm, as blocks' models are shared
- Frame spikes, what's left after the chunk crossing lag (48 to 145ms, now ~20ms release on gpu, done.md):
	- spawn bursts are the worst frames (merges 46ms, observers 47ms, debug): names (435 a frame, flecs indexes
	  (Identifier,Name)), PreInitialize and Initialize (each new entity moves 4 times), 3D label layout dirties
	- DataUpdate 11k and TextureDirty 5k a run, what follows the dirties
	- block decor and vox instances are ChildOf a chunk (a table per chunk), npc ui still a child, link it instead
	- empty tables: deleting them (ecs_delete_empty_tables every 5s, tried 2026-11-15) halved perf_fly's frames
	  (6000 to 2600): most are states entities pass through, deleted then made again (each new table runs ~380
	  observers, one a cached query). Fewer states (tags added and removed as events: BuildChunkSides 40k moves a
	  flight, BuildMesh 33k, MeshDirty 23k) would be the way, but those tags keep queries idle (below)
	- lod meshes as non fragmenting children stalled terrain generation (perf_stream), still ChildOf, find why
	- move other heavy systems from process counts to zox_sys_budget
	- tst tables_stream (guarded at 300 tables a step), perf_stream, perf_fly
- Where the cpu goes flying (2026-11-15, -O3 with tests, gpu, far 8, seed 666, ZOX_SAMPLE_ALL: every thread):
	- 66% in workers, 34% the main thread; ~25% of all of it is flecs walking queries (ecs_worker_next 13.5%,
	  ecs_query_iter 10.7%, flecs_query_is_trivial_cache_search 6.5% on its own: each of 16 workers walks every
	  table a system's query matched, empty ones too), ecs_has_id 6.8%, alive checks 6.4%, ecs_get_id 6%
	- octrees are not the cost: chunk_sides_system 8.2% (build_sides_dig 3.4%), flood_light 1.6%
	- ~6000 frames in 20s; frames over 25ms: 173, then 94 to 111 with bones, the combined vox and the renderer
	  child non fragmenting (tables in them 2849 to ~2000). What's left in them: app_gpu_end_system ~10ms (the
	  swap, top system in 102 of 111), merges ~7ms
	- the event tags stay (the user, 2026-11-15): they're there so queries idle on nothing, for larger draw
	  distances; the gpu swap goes down with vulkan
	- next: systems that mostly idle on fewer workers, the vox lod meshes and bake textures still ChildOf (33 and 42 tables in slow frames), quests and
	  dialogue pairs a npc
- greedy meshing for terrain: see Refactors (vox models done)

### Ideas

- 3D uis: canvas3_render_system gathers and sorts each canvas's elements every frame; keep the order on the canvas,
  rebuilt when its children or layers change (doc/tech/uis.md)
