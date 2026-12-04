# Refactors
Code to restructure, cleanup and optimizations. New features are in [todo.md](todo.md), bugs in
[bugs.md](bugs.md). Done items move to [done.md](done.md).

## Dropbox (Sort These)
- optimize and reduce tests times
	- use void space / min entities
	- tackle the bigges test times first
	- keep the records of latest test results up in doc/results.md to compare
- instead of extending cameras, just spawn a child stream point and attach to them
States, events and tags, by doc/tech/states.md (nf tags and observers for events, systems for heavy work, fewer tags;
profile each, systems and observers counted together):
- texts' dirty: keep the core Dirty / Update (doc/plans/core_dirty.md option 1) until texts show in a profile's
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
- Base blocks (stone, bricks, soil, sand) as blueprints (models/ins/block_blueprint.c, as the gravity cube)
- Model nodes: one observer on Begin calling the node's function by its NodeType (a table), in place of a system or
  observer a node type each that all check every node (sys/fill.c, colors.c, size.c, eve/mutate.c, traces.c)
- Maths: quaternion_normalized sets w to 0 (unused, remove it)

## Optimization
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

## Cleanup / Technical Debt
- remove any hooks and keep it all inside flecs pipelines
	- we want it consistent and easier to debug the logic
	- ecs practices
	- observers for reaction based logic

## General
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
- refactor GenerateModel to tag event
	- check any other bytes that can be tag events too
	- the idea is to reduce idling systems when the game isnt using them
- make text ascii instead of currently uses a custom indexing, ascii will make using strings easier with our text data
- Merge the voxel build code
	- same side octree building too
	- merged mesh face building
	- uv pass in a seperate system
	- ao in a seperate system
- greedy meshing for terrain (vox models done 2026-11-26, doc/plans/chunks_refactor.md phase 5): a big task, steps 5
  in [tech/chunks3.md](tech/chunks3.md) (Greedy meshing): textures repeating inside a merged quad (a tile's uv by
  fract, or a texture array), then lights (bake a face's 4 corner lights into its key, or relight by position), both
  meshers (cpu grid, gpu); measure perf_terrain, dig_light, lod_light_flash
-x Refactor character vox into sub entity
-x Single Vox for Grass
	-x split into sub chunks
- Move blockVox from models into blocks
	- just link it to model and tag it, no need to have it models
- Tooltip systems: a deselect closes by an observer (Deselect); the select stays a system, as an observer on Select a
  fast flick lost the last icon's text (tst tooltip_flick); tooltip_deselect_system is the flick's safety net
- Add locks onto all VoxelNode setters and getters
-x Refactor character mesh from its prefab
	-x vox / vox instance will be child
- Refactor the shaders and element render system
- Refactor Block Model Spawning out of block_vox_meta functions
- Refactor Texture Generation into Nodegraphs
- Make MeshDirty + and other bytes tags
- Make initialize systems just use an event / observer
    - moving them to callbacks
- make pickup collider a sub entity on player
- Move the key events out of the test functions
    - just add to a KeyListener component
- Refactor GenerateChunk to Generate, Generating, etc
	- GenerateModel
- Make chunk datas more self contained
    - dont use terraindepth, just use maxdepth property
- Remove state components and just use tags + dontfrag
- Refactor our timings from on system entities
    - spawn a profile entity (dataset)

## Tools out of the test harness (2026-11-22)
- Move the looking tools into bsh/tools (doc/engine/tools.md): body, poses, ik_poses, walk, punch, model, gpu_lights,
  gpu_mesh, compare_backends, compare_meshing, sample_report, code_stats. Those that run a `*_views` test become a
  game flag doing the job and quitting (as `--maps`, towns/dbg/maps_dump.c), the test then calls the same functions
  and checks what they make (the views a test checks stay tests, the ones only looked at become tools)
- A blocks tool (bsh/tools/blocks.sh, doc/engine/tools.md): every block's baked faces into tst/blocks/, and a scene of
  the placed model blocks (grass, flowers, doors) several times each, to see their variations

## The mouse turns the head, the camera rides it (2026-11-22)
- the look's pitch is the first person camera's own turn on the head: the head bone stays straight ahead, so other
  players see every player's head looking straight ahead (multiplayer), and what reads the look (the guard's swing,
  the body's lean, the dialogue aim) finds the camera first
- the mouse pitches the head (head_look_system's ahead), the camera on it at the eyes: the look is the character's
  state, free roam keeps it with no copy (LookHeld, LookHeldEye and first_person_look go), the lean's head turn and
  the dialogue's aim are turns of the one head
- check: the camera's height and looking down into the body (head_camera_offset turns with the head about the
  neck), tests pitching the camera (guard_pitch, free_roam_pose, dialogue_aim) pitch the head

## RenderDisabled to tags (2026-11-22)
- RenderDisabled a tag (Invisible), and one for not raycast or navigated to (DisableInteraction): it's a byte each
  draw reads; a window's tabs (ui/windows/ins/tabs.c) hide theirs with it for now

## Tests in their own place (2026-11-22)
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

## By topic

### Custom Phases
-x remove update loops and just use systems as functions

### UIs
- Centralize different uis
    - atm theyre a bit spread through different state events
    - For example screen fader is in 3 events

### Refactor Events/Properties To Tags
	* make event tag
	* add/remove instead of set
	* remove/add sysetm for a Update variant tag
	* update systems use hte Update tag [none]
	-o GenerateTexture
	- PlayerStateDirty
	- RenderLodDirty
	- NpcSpawnZoneDirty
	- ActiveActionDirty
	- StreamDirty
	- RenderDepthDirty
	- ChunkLodDirty
	- RenderDistanceDirty
	- GlyphSpawnedDirty

### Refactor Properties
- RenderDisabled
- BlocksSpawned
- ZeviceDisabled

### Refactor Reactionary Systems to Events
	- Tooltip Systems
	- Settings Spawning - InitializeEvent on App

### Remove old links
	- BlockLinks (lookup table, voxel value - 1 is the index)
	- BiomeLinks (lookup table, biome id is the index)
	- Still zoxc_entity, need a decision:
		- Target, ActiveAction, Clicker, ClickingEntity, WindowToTop, GlyphPrefab
		- not links: ComponentTarget, TaskbarWindowID (component ids), EventInput/2 (event payloads), DungeonWallType
	- Indexed arrays (order matters, not links): ModelLods, Chunk3Stack, ChunkNeighbors, Chunk2Neighbors, CombineList
	- ChunkEntities (reverse of ChunkLink, could become links)
	- Children + ParentLink (old hierarchy, move to ChildOf)

### Input Refactor
- Make input actions events instead of systems
    - Pause key - player_pause_system

### Remove old structs
	- LayoutParentData
	- ElementSpawnData

### Character Refactors
- Refactor character mesh out of character - as child
- Add character CombatState

### Tags / Events
- Use a generic Dirty tag, use for stats
- Refactor RenderDepthDirty, RenderDistanceDirty
- Refactor MeshDirty as tag
- Refactor BuildMesh - tag - BuildSkeletonMesh after
- FindNeighbors - make it trigger this on spawning - triggers neighbors if exists

### Unsorted
- SDL should be a module again
    - it will just add onto the App prefab and events
    - This makes it easier for Glut to be implemented or others 
- Rename Cubes - Geometry
- Move Bodys and Equipment to Parts with tags
- Move Texture tag from rendering to Textures
    - Just wrap gpu stuff in graphics, then do it all in textures before our rendering
- Rename Rendering: Geometry, used for meshes
- Rename LayoutSize as PixelSize, as well as ScreenSize, add to Core (generic af)
- Refactor settings spawning back to hooks
- Make Initialize a tag - dont fragment
    - remove at end of frame
- Make ChunkEntities use links instead of components
- Remove DeviceLink from zevices, use parent
- Remove Camera Datas - main_cameras ui_cameras
- Remove DeviceLink from Zevice, use parent
- Spawn finger entity during finger down - instead of just setting
- We can refactor all the links between enttiies as pairs instead of components

### Events
- Move sound systems to events too
    - pickup_sound_system
    - land_sound_system
- Remove state systems and just use event components with listeners

### Devops
- We need docker libraries to be seperated from regular ones
    - for docker.sh - add docker tag in build.sh
    - then make libs use seperate folder

### Tooltips
- Refactor Tooltips as events
    - Make the event store multiple functions
    # Probably the tooltips can all just be events - systems arnt needed for these

### Apps
- Move sdl/glut/glfw/headless into core as wrappers or not idk... we havnt actually wrapped yet!

### Data
- Remove build states when not building (60ms)
    - chunk_mesh_colors_trigger_system
    - ChunkTexturedBuildSystem
    - SmoothLightsBuildSystem
    - BuildMesh

## Chunks, nodes and ui
- Refactor: Stream Terrain Chunks from terrain, not chunks, just spawn there
	- Keep setting the lods in chunk systems though as can be multithreaded

### Nodes
- Add color hsv limits like the size later to the color node
- Color node should set a reference name
    - fill can use this instead of hard values

### transforms2
- Add a matrix path for entities with `Position2`, `Rotation2`, and `Scale2`. Keep `DisableTransform` filtering and let `Scale2` take precedence when both scale components are present.
- Extend `transform2_matrices` with a rotated, nonuniformly scaled entity and verify its matrix against a known point.

### Ui
- Refactor taskbar as entities and add the Mirror UI there
    - so its easier to add the new mirror button

### Skinning
-x Add BoneOctree
-x Set Bone values when we place items into body
-x Convert Bone values into weights instead of using sizes

### ChunkTextured Refactor
- Spawn a Terrain chunk as test function
- Spawn a TerrainChunk with no Mesh and child Renderer
	- fix systems to work with new terrain chunk

### Chunks
-x seperate Chunk into Chunk + Render
-x after chunk3 refactor, use a render per lod, instead of regenerating everytime
- add local chunk lookups for block indexes
	- Prevents Updates messing up Chunk Save Data

### Chunk Refactor
- Fade in Chunks
-x Spawn Hierarchy + inspector when we spawn our Vox Test
- Spawn the Vox test without renderer, and use child as render
	- refactor the mesh building functions for this use
- Switching LOD Meshes should
	- fade in and out the switch
	- when fadeout completely they get disabled
	- when fading in, they get enabled (entity enabling)
-x Refactor Chunk to Chunk + BlockMaterial + Lod Render
-x chunk = chunk + renders (seperate)
- Generate sides per Chunk3Material (sub entity of Chunk3)
-x Spawn Chunk3Render entity per LOD level when RenderDepth set
-x Refactor models to just spawn one vox model and multiple render objects as children
	-x Make lods just use the same model, no need to create 5 models per slime
	-x just generate per each level - set with shapes per node level

### Extras

-x Refactor Settings to Entities
- Move Damage outside of MeleeSystem and add a DamageQueue onto the terrain chunk
-x Change Settings / Options UI as entities data
-x Change Taskbar as entities data
- Move TexturesSize + TexturesDirty to Textures module from Rendering
- Remove any Hook use and just use system states
-x Reduce systems total

### Refactors
- Refactor texture generation to blueprints
- Remove any random delays, and make the state changes timed instead
- Remove refactor Vodes spawn code
-x Replace Chunk VoxLinks with Parent calls
- Refactor Model Lods -> one model, just create mesh per lod
-x Refactor 3D UIs to use 2D UI stuff
- Remove struct use from spawn_block_vox_meta
-x Remove Duplicate UI prefabs
-x Remove structs from UI prefab use
-x Remove spawn_window_users use
-x Remove all spawn_window_users's
- Compare raycasts based on priority
	- Raycast Solid Blocks, Character, Non Solid Blocks (Grass)
- make shape type and centering part of painting as well - use fill system just with diff byte for checks
- refactor soil/blocks into nodegraphs for models
- link nodegraphs to realm's nodegraphLinks
- list uis should just reposition inside system when children dirty
-x taskbar data into entities
-x settings data into entities
-x remove sdl_image and use BMP imports
-x ~~remove sdl_mixer and use another simpler audio lib~~ (sdl audio, mixed in src/sounds/mix)
-x upgrade the texture for the item frames
- Terrain loading and finishing should be overseen by GameState and not Player events
-x Move character/block name generation to system under new module Names
-x Add a tooltip that just stores a string - no need for event every time

### Voxel Links Side Table
- VoxelNode reuses `ptr` for children or an OctreeLink (type 255), so every octree function must check the node type (`octree_children` helper)
- Idea: move links out of the octree into a per chunk table keyed by position + depth, then `ptr` always means children and every octree function is generic
- VoxelNode could drop its `type` byte (stays 16 bytes from alignment anyway)
- Cost: a table lookup to get a voxel's entity, instead of the octree walk
- History: links used a table before and were moved into the octree, as the table had speed issues. Benchmark (stress test) before trying again

## Sounds and Music
- Lag spikes (up to 96ms): sound generation, a whole sound in one frame when it spawns
	- measured (debug): a 1.3s choir note 290-670ms, a 2.8s cello note 60-100ms, choir 330ms per second of sound
	- music pads and jingles play choir and cello notes, the spikes
	-x 1. choir and cello are wavetables: one cycle built per note, read at its phase (choir 330ms -> 3ms a second)
	- still slowest (debug, a second of sound): unique 29ms, flute 27ms, harp 24ms, soft piano 17ms
	- 2. cached instrument tables: generate base waveforms once, reuse them, add noise, breath and vibrato
	  in a pass while playing (see Sounds: optimization)
	- 3. long notes generated over a few frames, the start first
	- tst: every instrument generates a second of sound under a budget (sound_instruments logs timings)
- Optimize sound generation (see Lag spikes above)
	- reuse base instrument waveforms (sin tables, harmonics) instead of generating every note
	- noise and modulation as a processing pass while playing, in the mixer
	- instruments as entities: their settings and cached wavetables as components, notes link to them
- Opt: sound_generate_system by using preset sound data + mods
- Opt: Spawn Sound Samples on Realm Start, then use this data in generated sounds - optimized sound generation
- sound_generate_system - uses too much still

## Terrain and Chunks
- Flying's slowest frames now: new tables while streaming (16%), colored chunk meshes (9%), tst perf_fly
- Remove trigger system for lods
	- just update neighbor of updating chunks inside stream systems
	- atm the faces stay sometimes between lods
- Current Terrain Chunk Refactor:
	- Move spawn gpu stuff to initialize mesh systems
	- Frustum should account for sub meshes
	- We should set bounds of chunk sepertate to mesh
	- Next:
		- Add extra stage for Sides - ChunkMaterial
		- Add second block with lava material for test
	- Systems: GenerateChunk, GenerateSides, Generate Mesh (children)
	- New Systems: chunk_mesh_spawn_system, Chunk3MeshTrigger2System, Chunk3TexturedBuild2System, Chunk3Sides2System, chunk_mesh_slow2_system
- Refactor Terrain Chunks to use LOD mesh entities instead of singular chunk
- Prioritize Chunks higher lod first
- Also process double if the lod is less, per depth
	- use a point system for counting processing based on depth levels
- When chunk updating, create an update group
	- first check neighbrs, if it has an update group
	- if any do, we use that instead
	- When pushing update, just check the group if all chunks on are done
	- This basically keeps them updating in groups without the need to check entire terrains Chunks
- Make a better slow chunk system - perhaps a queue to terrain, when theyre done just remove them from it, to track
- Queue new chunks - so it doesnt lag
	- TerrainStreamSystem is basically just spawning new chunks
	- Tunks Lod updates happen elsewhere in threads
- Add a queue for spawning new positions, do like 256 checks per frame for terrain for spawning, so its delayed a bit? only if still lagging with new stream systems
- Chunk meshes should only be spawning if materials per side > 0
	- Ignore spawn mesh if air or if no visible edges
- also switch chunk depth to 5 + double scale so its 32x32x32
- Add dictionary to chunk data, so it maps the blocks to the block ids, and then make the block ids generate from realm ids so it stays consistent after changes
- Opt: ChunkNeighborSystem
	- On Init - add to neighbor directly from the init chunk
	- On Spawn - grab directly there from dictionary on terrain
- Opt: also add back the color uploads for chunk meshes - MeshColorsDirty
- Remove DeactivateDelay on chunk meshes and build new system for this
- ChunkTexturedBuildSystem - 28ms idle??
	- should we be removing states after?
- ChunkFrustumSystem [20ms]
- ChunkColoredBuildSystem
- Ref: Remake RenderDepthDirty for TerrainChunks, setting per system instead of zoxc_state

## Generation, Biomes and Regions
- Consolidate structure placement in generation: trees (vegetation_draw_tree), town walls, homes, roads, dungeons
  each place a shape and clip it to the chunk drawing it, the same pattern written again each time: one way to
  place a structure (where, its seed, its bounds) and draw a chunk's part of it, with one across chunks test
- Opt: height_map_system lagging, use LODin g for HeightMaps / Tunk Generation
- Refactor: Tunk Generation should have lodding as it currently lags
	- if still lag at per system limitations
- Tunks to use Quadtrees and LODing
- Optimize the different block generation
	- lags on realm load (for my arm pc)
- Tunk LOD Levels
	- So we dont generate maps for far away chunks

## Blocks
- Blocks: refactor them onto the realm, biomes pick theirs by random rules (still variety in dirts and others)
- seperate block spawning more from the realm,break it into biomes and modules
- remove use of global voxel indexes and use BlockLinks from realm
- Refactor spawn_block_vox_meta and remove structs
- Finish removning all spawn_block_vox

## Models and Vox
- Refactor Generation systems into nodegraphs, for block voxes
	- bricks_model_generation_system for example
	- this will let us reuse many of the same functions easier with node graphs
- Refactor the model to generate all chunk meshes
	- refactor vox color builder to use parent
- Refactor Models to nodegraphs for soil, stone, etc
- Ref: Make models just use one vox with multiple Renders Underneath, atm it spawns 5 models and regenerates everytime
- Refactor Colored Vox to use same ChunkSides system
- Convert Vox Model to use ChunkMeshes
- Refactor Vox Model so meshes can be underneath them
- Big one is making Vox + terrain use same ChunkSides code
	- make vox use chunksides
	- refactor vox mesh outside of vox itself
	- Seperate out UVs generation from Faces, so they both use same Mesh Building
- Make the chunk colors use same system to build mesh
	- we can just add uvs in for textured system
- MeshDirty should set for diff data - bitfield - Mesh + UVs + Colors etc
	- and keep set in systems that upload them
	- keep them all modular
	- keep it all centralized in rendering so we dont have to do the same work everywhere
- Eventually we need multi chunk characters, cause their updates lag (see Future, multi chunk models)
	- max depth 4-5 for mesh build times

## Characters and Npcs
- optimize npcs
	- just spawn closer to player, so not as many for now
- Optimize the npc spawning
- Refactor Character - Vox model can be underneath them
- Rft: Make GenerateCharacter states and byte type
- CharacterLoadSystem - Just load character from system using load state
	- streaming should just work seperately to character positioning

## Bodies and Animations
- Tweens: an AnimationEndEvent (a function, like StreamEndEvent) called when one ends, AnimationDeletesTarget becomes
  one handler of it (ui_pop_out passes a delete), anything can react to an animation finishing
- Retype ChunkSize as byte3

## Combat, Skills and Stats
- Damage system refactor: more streamlined (one path from a hit to its damage, its sounds, its effects), with a stress
  test for big npc battles (many npcs fighting at once: damage events, frame time, nothing lost or doubled)
- Refactor Punch mechanic as just the way damage is added
- remove StatLinks just use children and queries

## Items and Placing
- Remove crafting users reference and use normal item ui for craft ui
- Fix item drop from terrain, so it works in same pipeline as others (sync point reduction)
- Refactor OverlapEvent to Overlapped state with a system in items

## Quests and Dialogue
- spawn dialogue inside character spawning for realm, so its in one spot
- Each character type - spawn dialogue there

## UI and Huds
- disabled elements as one reusable state: ClickDisabled blocks clicks but has no look; the grey is picked only as a
  list toggle spawns (SpawnListElement.disabled, i.e. an unsupported setting), never updated after, and sliders,
  buttons and icons can't be disabled. An observer on ClickDisabled greying any element's fill and font (and back)
  would make it the one switch (ask first: how elements get their colours)
- Refactor ListPositionDirty and ListSizeDirty into tags
- Make layout positions recursive too - so it updates in a single frame
- Make all ui shaders use transforms like render texture does
-x Refactor the taskbar button to window using links
	-x Fix taskbars again properly linking to windows
- rename data_grid stuff to ui_grid if its there
-x Refactor Layouts by using LocalPosition2 instead of CanvasLayout

## 3D UI
-x Make 3D ui use layouts
	-x test the canvas
	-x layout to local position
	-x Position2 on prefab stack gets shifted to Position3
	-x TextSpawnSystem just uses a ZigelPrefabLink instead, handling both types
-x Refactor 3D UI to use layouts
-x Refactor Statbar3D to use Element2D data, merge the ui code
	-x we simply translate the layout2D information into the 3D transform space
-x I really should just link player to a canvas 3D - then i can spawn/remove from that normally

### 3D UI Refactor
-x Create a simple Canvas with Elements in each corner
-x Use same data but pass through layout3Ds, that use 3D rendering and transform data
-x Test will render the canvas in front of camera at different distances and rotations

## Map
	- Make maps use GridDirty instead of manually positioning
- Make Camera Z + and remove maps ui FLIP hacks code

## Rendering, Lights and Cameras
- Plain gl buffers still kept in globals, remade by gpu_restore hooks: the line instance buffers (lines3), particle
  instance buffers (particles3), the 2D textured square mesh (rendering2); could be mesh entities
- grass meshes: a tall grass block is 18k triangles at full detail (tst vox_instances_stress --gpu --release logs
  it), each stalk voxel its own shade so no faces merge; one colour a stalk would let its sides merge into a few
  quads (asked the user first: it changes the grass's look); greedy meshing plan: doc/tech/chunks3.md
- Cube lines (cube_line_render_system) and quad lines still draw an entity at a time: instance them too (gizmos)
- Make MeshColorsDirty do similar check to MeshReady - MeshColorsReady
	- fix it up in light3_build_system
- Refactor texture generation to use nodegraph + nodeprocess
- remove GenerateTexture after use
- Make GenerateTexture a byte again - so we set per system
- Calculate the camera transform before uploading to shader
	- atm it calculates in the vert shader, not good
- Lines: Line Instancing
- Add instancing to lines so we can test it easier the lights
- We could have MegaChunks again, 4x4 chunks, and then cull them first with the Frustum + bounds checks (this is just a quicker sweep)
- Move particle and bone rendering systems into rendering module
- Refactor Chunk Render systems back into Rendering module
- Move chunk render back to rendering module, and just link to material
	- keep all rendering stuff there
- Redo all my destruction hooks like MeshGPULink - remove DTOR for OBSR
- Finish converting icons to bmp
- We can even raycast check against chunks to further reduce whats rendered...?
    - test out better chunk culling using raycasts against the terrain
    - Can we hide behind mountains to improve culling?

## Gizmos, Debug and Tools
- Refactor Manual Tests into app-owned ECS definitions with explicit actions for engine state changes.
- Refactor Cheats into app-owned ECS definitions with player and realm prerequisites.
- Remove Debug options and just put in Gizmos
	- Transparent Meshes
	- Render Bones
	- Paint Bone Weights (the Paint Weights debug setting, paint_weights)
	- Disable NPCs
- Refactor DoubleDataMax - system timings - use a seperate entity
	- with system link

## Editor
- Virtual list scrollbar drag: one walk (it counts the rows in one pass, then walks to the page)
- Game level build defaults: a game sets its own (zedit keeps logs and entity names in release: its hierarchy and
  inspector show #ids without them), then bsh/zedit.sh goes; zedit
  logs "Game has no skybox" at boot (an editor without a sky: not an error)
- Shared ui textures: spawn_image clones its texture per image (clone_texture_data), so every fold arrow, icon and
  item image uploads its own copy. Let images link one texture instead (MeshTextureLink to a source with the
  TextureGPULink), without a per element lookup every frame in element_render_system. Measure gpu buffers and
  frame time before and after, test it (icons, items, fold arrows)

## Saves, Realms and Game States
- SaveTransformSystem using States
- Save Options to disk from a system - OptionsDirty
- Player State Refactor
	- Remove just use disables etc
- Game States
	- Controller all players centrally from game states
	- single state machine for games
	- Remove GameStateTarget
	- Use a listener event for modules
- remove all realm macros and just use state in their own systems (RealmItemsSpawnSystem, ClearSystem, etc) - wait clear can be a macro tho
- Realms: use node system
- Refactor: load files on boot and not per realm
- Remove Realm Links components, just use Children
- Replace Generate components (GenerateTexture, GenerateRealm, GenerateTunk) with core one
- Add GenerateProgress, and add to it when generate state begins, remove when ends

## Engine and Refactors
- Events: StreamEndEvent (and other function events) to observers
- add a features.md with all features by module
	- we can write whats missing / vs game engines
- Thread safety (doc/engine/thread_safety.md, tst pipeline_syncs):
	- 10 merges (from 19), under 10: the transform chain is 5, billboards could rotate inside the hierarchy walk
	- stream_npcs segfaulted once in a full suite run (before the octree barrier), watch for it
- Refactor BlocksDirty to non state
- Add WindowTitle property and spawn Header of window in system
	- decouples the header code from spawning
	- keeps spawning purely for data setting!
- We should not have restore/dispose systems
	- just use query
	- as systems cache their results per frame
- Add event listeners that can handle multiple events
	- use this for game state
	- modules can add too prefab_game's state change listener
	- use this for options
	- can massively reduce systems
- Add delays to queue so its frame timing independent
- Fix logs in build system, should become alot cleaner
- Fix import workflow - make import call
- Remove more VoxLink use if its from chunk/tunk/region / use parents
- put more entity component checks everywheres
    - zox_has, safety_checks, catch them during testing

### Engine refactor

1. Write `bsh/tools/module_deps.sh` to trace dependencies between modules and generate `src/modules.c`. Show the symbol and source location behind each edge so backward references and cycles can be reviewed. Generate a stable include order, preserve current startup registration, and check that a second run produces the same file.
   - The first pass reports source-level candidates. Run `bash bsh/tools/module_deps.sh --module _` to review the foundation. Regenerate with `--write`. GCC probes each discovered module against the foundation and successive groups of compilable modules. Flecs imports follow that order subject to registration dependencies. Use `--check` to detect drift.
2. Compile the foundation (`src/_/_.c`) as the first separate object. Expose shared declarations in `src/_/_.h` and keep definitions, including private debug state and shared Flecs IDs, in their owning module. Keep the remaining modules together in `main.c`. Cache objects per build configuration and track included files so public header changes rebuild every consumer. Time the same focused test through `bsh/tst.sh` before and after the split. Verify that a private foundation edit rebuilds only its object and relinks, and that a repeat with no edits skips compilation.

   - Started with one object each for core and transforms, containing their extracted component IDs and the IDs owned by their submodules. `bash bsh/build_headers.sh` generates an owned `_.h` for each from its component ID source. Continue extracting functions and types at these boundaries. When a submodule becomes optional, use the same selection for compilation and Flecs registration.
3. Remove the base-build Python dependency added for the interface generators. Keep it packaged for now so CI works, then replace `component_interface.py` and `module_deps.py` with shell or C tooling

The [modularity plan](plans/modularity.md) covers build baselines, the Flecs macro changes and the later module-by-module rollout.

## XR
- Get a stable 11.1ms worst streaming frame for Quest 90, at near 4 / far 16 without reducing detail. The desktop
  proxy's baseline worst frame was 19.3ms: 12.4ms systems including gaps, 5.9ms Flecs merges and 0.2ms remaining work.
  Within systems: GPU grids 3.2ms, GPU upload/dispatch 1.3ms, light flooding 1.2ms, and other systems/gaps 6.7ms (the
  largest gap, 2.6ms, is included, not extra). The merge had 2,095 adds, 570 removes, 94 sets and 16 new tables, mostly
  BuildMesh/MeshDirty; observer time is already included in merges and worker spans can overlap. Target the combined
  other-system/gap and merge costs, not GPU grids alone. See doc/tech/experiments.md for rejected approaches.
- The body following the head (`xr_body_turn_by`) by a torque, not setting its rotation (doc/tech/physics.md), keeping
  the view still (`xr_body_room_turn`)
- Spawn 2 XR Eye entities that are cameras
	- XRRender Systems for them
- UI consolidation (2D and 3D from the same code, doc/tech/uis.md), each removing a 3D-only copy:
	3. one "under the selected ui" tooltip rule: tooltip3_follow_system (3D) and tooltip_navigated_system (2D)
	- check the size after each: bash bsh/tst.sh code_stats (baseline doc/data/code_stats.txt)

## Tests
- Test realm: tests make their own data, not the game's (doc/engine/coding_standards.md)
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
- tst body_views into models (src/controllers/tst/body_views.c now, in game round the player): spawn a character in
  the void like model_views (its own realm on the main menu, no terrain, gray, each view filtered to it), any
  character kind (zox_tst_model=<name>), bash bsh/body.sh
	- later for debugging animations: walk, swing, raise an arm, a screenshot a few frames apart (a strip per view)
- reduce time of quests tests - just spawn minimal entities, spawn realm children manually, seperate world etc

## Optimizations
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
-x 2300 tables again, try reduce fragmentation
-x Streaming has a spike, make sure to display the biggest system spike per graph
	-x write a test for streaming spikes: perf_stream, perf_fly (flying, --maxnpcs), --profile, ZOX_SAMPLE
	  (doc/engine/commands.md)

## Ideas
- Can we hide behind mountains to improve culling?
- 3D uis: canvas3_render_system gathers and sorts each canvas's elements every frame; keep the order on the canvas,
  rebuilt when its children or layers change (doc/tech/uis.md)

## Pets
- remove any use of user macros from user data
	- just reuse their prefabs and add tags
- use functions like spawn_window, or spawn_user_grid inside those uis
- move sand/wood/stone into biome blocks

## Low Priority
-x Make MeshColorsDirty do similar check to MeshReady - MeshColorsReady
    - fix it up in light3_build_system
- Refactor spawn_block_vox_meta and remove structs
- Refactor OverlapEvent to Overlapped state with a system in items
- Add instancing to lines so we can test it easier t he lights
