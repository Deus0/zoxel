# Todo
New features, by module. Bugs are in [bugs.md](bugs.md), refactors and optimizations in
[refactors.md](refactors.md), finished work in [done.md](done.md).

**Contents:** [Sounds and Music](#sounds-and-music) · [Terrain and Chunks](#terrain-and-chunks) · [Generation, Biomes and Regions](#generation-biomes-and-regions) · [Towns](#towns) · [Blocks](#blocks) · [Models and Vox](#models-and-vox) · [Characters and Npcs](#characters-and-npcs) · [Bodies and Animations](#bodies-and-animations) · [Physics and Movement](#physics-and-movement) · [Combat, Skills and Stats](#combat-skills-and-stats) · [Items and Placing](#items-and-placing) · [Quests and Dialogue](#quests-and-dialogue) · [UI and Huds](#ui-and-huds) · [Map](#map) · [Rendering, Lights and Cameras](#rendering-lights-and-cameras) · [Gizmos, Debug and Tools](#gizmos-debug-and-tools) · [Editor](#editor) · [Inputs](#inputs) · [Saves, Realms and Game States](#saves-realms-and-game-states) · [Local Coop](#local-coop) · [Networking](#networking) · [Args](#args) · [Devops](#devops) · [Platforms](#platforms) · [XR](#xr) · [Tests](#tests) · [New](#new) · [Whimsy](#whimsy) · [Future](#future) · [Zixel](#zixel)

# Sounds and Music
- Music per biome: each biome its own track
- Battle music: plays in combat, faster, gets the blood pumping; a battle track built on synths, inspired by the
  Metroid Prime theme
- Synth instruments (a pad synth?), for a Metroid Prime like sound
- A harmonica (Zelda OOT's Song of Storms) or an accordion
- A town song: based on Song of Storms, more cheerful but still a bit eerie
- A different track while a dialogue is open
- Musicians' mistakes: now and then a wrong note (a neighbour), quickly corrected, or a little out of time
	- in perform_song; tst music_compose has to allow them (it checks every note is in key)
	- noise and detuning added to a note after it's made, per instrument entity
- Landing hard: damage and a thud by the fall's speed

# Terrain and Chunks
- Marching cubes terrain meshes as an option (smooth terrain), as a test first
- Water (the block, its rippling texture and blended meshes are in, tst water_block; the sea, lakes, flowing and
  swimming are done, doc/tech/water.md)
	- rivers
	- play test water levels: dig by a lake, pour water down a hill, take a source away (does it look right as it
	  drains? the falling column's sides)
	- play test swimming: sinking speed, the stroke up, climbing out onto a shore, the underwater fog's thickness
- Fade chunks in as they appear, and fade between lod meshes instead of switching them at once (less jarring)
	- a material for it: a tag while fading (drawn transparent), removed once faded in
	- interrupted fades turn round and fade the other way
- Don't change the streamed chunks while the player's body overlaps a chunk edge; wait until it doesn't
- Chunks with a save file: flag them, then load their contents a lod level at a time
- A seed per chunk, so npcs spawn the same every time a chunk loads
- Stream a region only at a new game's start, just enough to place the first town and spawn the player

# Generation, Biomes and Regions
- Population: more info per tunk (who lives there, how many), a level per region (like Trove), regions harder the
  further from the origin (the world's scale to decide)
- More natural mountains
- More natural grass and mushroom placement
- Dungeon zones: a zone like mountains and towns, where a dungeon core spawns and slowly builds its dungeon
	- a dungeon entity exists only inside a region at SimulationLod 0 (the player's region and those next to it)
- Structures across chunks: trees stay in their tunk by design (cells line up with tunks), their trunks and
  canopies cross chunks vertically fine (tst vegetation_across), but anything bigger than a cell (big trees,
  ruins, houses) needs planning before chunks draw it: place it in its region (regions/fun/place.c), each chunk
  draws the voxels of the structures overlapping it, like towns into tunks (regions/fun/tunk.c)
- `--findtree`: the player character walks to the nearest tree on its own, with the npc ai's move to a target, so
  npcs can use it too (find a tree, a home, food) and a test can watch it get there
- Caves (design in doc/gdd/caves.md): 3D noise first (and its test), then cheese and spaghetti carving, then worms
  planned by regions
- Biomes use their climate: hot ones drier blocks, cold ones snow on top, moisture sets vegetation density
- Tune zox_biome_blend (the climate distance a blend fades over, 0.035 now) by eye in game
- Region seeds from the realm's seed and the region's position; mountains generated from them
- A biome's colours based on the biomes before it, so each stands out
- A biome map per region, to coordinate what's placed in it
- Regions: destroyed when out of range, lod levels, links to their towns and mountains
- Lookout towers round the map: big, scary, with monsters
- Bred block populations: a fullscreen scroll view of spinning vox models (render textures), each one of a
  population that breeds by rules; the final population becomes the biome's blocks
- Realm colour themes: colour picking centralized in the realm, a theme picked per realm, colours given to
  entities and blocks from it

# Towns
- play test: make towns feel more natural (less grid like)
- Windows in homes: a transparent block light passes through, in some home types only; for now, holes as windows
- Town age: older towns are flatter (heights), bigger, with more buildings
- Homes: tilted foundations for poor npcs (homes stand level now)
- Homes: keep their door steps clear of neighbours (two homes close by, steps meet the other's levelled ground)
- Regions as top level data (2026-11-22):
	- regions unload like tunks (they stay once spawned now): spawn the 2 regions round the streamer (now: the 3 x 3
	  round each streamed tunk's region, for highways), with lod levels like tunks
	- tunks drawn before a region 2 away came see none of its towns (highways at the stream's edge can differ)
- Town walls more organic (2026-11-22): the wall is a rounded rect with a little noise now (fun/town.c town_shape),
  still reads too regular. Next: grown from the seed, a blob of overlapping district rects (a core round the square,
  districts grown off it and each other), the wall the band in from its outside edge, the edge wobbled a block or two
  (town_shape_depth's API stays: homes, roads, lamps and the gate already use it)
- Roads and highways: bridges over water (a causeway now, the ground filled up to the water's top); highways go round
  mountains by dropping nodes and links (a gap in the lattice), links could bend round instead; npcs walking them
  between towns; the lattice's links are straight lines, bend them at a midpoint by noise
- Street lamps: firefly particles round their heads (regular ones for now); a rounder model (think Hollow Knight)
- Multi room homes: inner walls splitting a home into rooms, doors between them, rooms sized by the home
- InTown for every character (in_town_system is players only now): town buffs, villagers knowing their town
- Heights averaged between neighbouring chunks in towns
- Homes' blocks linked from the town (floor, roof, wall, door), and homes built of different materials
- A road from the town's middle to its gate
- Thicker walls, gates that overhang more
- The spawn and respawn point inside a home, facing out the door
- Villagers: a tag for npcs living in a town, and roles (a mayor..), a jobs module

# Blocks
- play test: particles when you hit blocks (see block destruction below)
- Rotate a bed or door before placing it (a key or the wheel); placing turns it to your facing now (52d6d0b3d)
- Multi blocks (beds, doors):
	- beds: sleeping lies you down, the eyes close, "Wake" stands you up (vodes/beds); play test it
		- the climb onto it with the bones (ik): pushing up with the arms, a leg up onto the mattress
		- npcs sleep in their homes' beds (character_sleep / character_wake)
		- sleeping skips the night, sets your respawn point to the bed, heals while asleep
	- play test doors (right click opens and closes them, vodes/doors): the swing's direction (to its back, away from
	  whoever placed it), the creak and the shut, walking through; it's passable as soon as it starts opening and
	  solid as soon as it starts closing (someone in the doorway is pushed out)
	- npcs open doors
	- a door's collider follows its mini voxels as it swings (bugs.md has it swinging through blocks)
- Grass sways more as you walk through it, with better pass-through sounds
- Block destruction:
	- particles spew out of the block in the colours of its mini voxels
	- hit a block's side and its popups fly out that way
	- better popups: curved paths, changing colour
- Tall grass: a second block, tall_grass, its model 2-3 blocks tall sometimes
	- a world model (minivox or blockvox) linked to several voxels
	- needs multi chunk vox models
- Strange names for blocks; the label shows the soil type
- Soil models: a random chance to shift the colour as it digs down
- Better dirt and wood models; a town dirt model (stone like, rounded pebbles); variant models for more block voxes
- Power (doc/tech/blocks.md, ActiveOctree): manawires and power generator blocks. A PowerOctree beside the
  ActiveOctree (worked out on load, not saved, as light is): power spreads from generators through wires, and
  switches doors, lamps and gravity cubes; a coarse lod reads its children's max

# Models and Vox
- Node graph variables, set per process: i.e. a head blueprint's l_eye_size and r_eye_size feeding its paint
  sphere's fill node through an input node
- Slimes by wave function collapse, like pengus and chooks: one blueprint for all three slimes, each its own inputs
  to the wfc node (needs node graph variables, above), the original slime one of the variants; keep it within the
  architecture's rules
- Hats by wave function collapse, made to fit the heads (magic equipment in the story)
	- import the flower, make 8 variations from it by its seed and wfc
	- see how flowers use variant models (model groups)
- A chicken man head: like the human one, red and white or similar hue contrast, a mohawk or feather, a beak.
  Iterate its blueprint with tst model_views
- A node process entity shifts its seed as it runs, so each node gets a different random
- A size node with min and max, shifted to the model's depth: one blueprint for every slime size, no float3 ratio
  when spawning models; blueprints vary their size by seed with it
- Paint detail: clamp options for tiny details
- Then npcs (ai) spawning chickens and cookies
- A spawn spots node, for some variation
- Vox frames: a model swaps between several voxes (animation)
- Voxel item textures 2 pixels larger: one pixel of outline, one of air
- Decay animation: an instanced vox turns unique so parts come off it a piece at a time; reversed, it turns back to
  instanced at the end

# Characters and Npcs
- Npcs in towns wear random hats (a third none), hats generated per realm with node graphs
- More variation in town humanoids; female humanoids
- Shirts and shorts look too samey: an art pass, more distinct silhouettes, trims and patterns, adding blueprint
  model nodes if the current boxes, bevels and paint can't make them
- Patrol paths and routines for npcs (by the time of day)
- A sphere collider under npcs that detects nearby characters: spawns and removes their name labels and markers
- Noticing (post mvp, close by is fine for now): npcs notice you by hearing your footsteps (louder running, nearer)
  or seeing you in a vision cone (in front, in range, not behind walls); their glance (ai/sys/glance.c) and turning
  come after noticing
- Boneless npcs (slimes, critters) turn their body to a player they notice (rotate_towards), steadily:
  rotate_towards' PD is underdamped (kP 4, kD 0.5), measure the overshoot first; a tumble or hop fights
  stay_upright_system
- Npcs remember where they were and walk back home: a despawned npc returns at its home now (NpcHome, its seed),
  it should come back where it was and path home. Needs pathfinding (doc/plans/pathfinding.md):
	- pathing octrees: walkable space from the voxel octrees, coarse nodes for long paths
	- A* over them, npcs follow the path; wandering and returning home use it
- Adding or removing a body part: its item slots go with it, the body ui refreshes, the pose stays (the camera and
  head where they were)
- Detachable body parts: a "detachable" line in the tooltip, a slightly different frame colour
- Npc drops: one item picked at random by rarity, from its body parts and inventory, not everything; player
  characters still drop everything, for a chance to pick it back up
- Monster spawn zones per kind, none round towns; npcs spawned from spawn maps in tunks
- Npc labels spawned and removed as npcs come near the player
- Npcs being baited by the player keep running round them, or run away
- Some npcs attack you on sight
- An AOE skill npcs use at low health, with particles
- Npcs' skill range: their raycast range from their skill's range, ActiveAction on npcs (active_action_range_system)
- A death event for characters: xp to the killer, a sound
- Player death: the camera taken off in the death state
- A debug view of an npc's voxel positions (porcupine style)

# Bodies and Animations
- Crouch polish (doc/tech/bones.md, tst crouch, bash bsh/walk.sh)
	- the upper body leans a little ahead crouched (the spine's lean is XR's now and owns the root's place: share it)
	- a smaller collision body crouched (Bounds3D lower, stand up only with room above), to fit under low gaps
	- crouched you don't walk off a ledge (stop at the edge, as sneaking does)
	- first person: the camera takes part of the walk's head bob (3.5cm on a 1m body), a setting for it
- Feel like a AAA game: weight, readable motion, the body reacting to the world (each with a gif test, tst walk_views)
	- starts and stops: a lean into the first step, a settle when stopping, not the walk's blend alone
	- turning: turn in place stepping (the feet planted past an angle), lean into turns walking and running
	- running: its own gait (longer strides, lean ahead, arms bent 90 pumping), not the walk sped up
	- feet on slopes and stairs: each foot's ik to the ground under it, the hips down to the lower foot
	- landing: a squash on the knees by the fall's speed, a stumble past a height; a jump's crouch before it
	- hit reactions: the body flinches from where it was hit (an additive turn of the spine and head, eased off), a
	  stagger on a heavy hit, hit stop (a few frames held) on a landed punch for weight
	- anticipation and follow through on every swing: the body winds up, overshoots, settles (dat/swings.c poses)
	- look at: the head and then the spine turn to what the eyes look at (npcs to the player, the player to its aim)
	- hands on the world: a hand on a door it opens, on a wall it walks by close, on a ledge it climbs
	- idles: breathing (the chest's scale), weight shifts, a look around; each character kind its own
	- death: a ragdoll (the bones to physics bodies, joints limited), or a fall animation into it
	- first person viewmodel: the arms sway with the look's speed (inertia), bob with the steps, a recoil kick
	- the camera: a small shake on hits and landings, a dip on landing, a kick on punching (settings to turn them down)
	- silhouettes readable from far: poses that say what a character's doing (a raised guard, a wind up)
	- additive layers: a breathing, a flinch, an aim on top of the walk, so they mix instead of fighting
	- a swing's speed from the walk's speed and state (WalkSpeed, a byte from the max speed)
	- dropped items in the world bob and turn (a sine)
- Taller characters, up to 3 blocks tall and 2 wide, with bigger doors, for other races
- Limbs' organic shape needs polish, and an art pass on shoulders against shirts (the poking was fixed: tst
  chest_weights)
- Equipment and body uis laid out from the body itself: the slot uis placed by the skeleton's form, so a dog or an
  8 armed being works too
- Slots on parts, not fixed:
	- slots belong to the item: a chest has a shirt slot, a backpack slot..
	- removing a foot removes its shoe slot, from the ui too; a shoe worn there goes to the inventory, or drops into
	  the world
	- gear comes off freely; parts only from the end of a limb inward
	- tooltips: slot names on body parts and gear, the slot type over an empty slot; slots that can't be used greyed
	- a body part's tooltip shows its PartLinks and AttachLinks
- An animated ui overlay for the punch
- Switching actions: not while one is active, and a global cooldown after a switch
- Footprints on the ground
- Blueprints: a cylinder shape for fill nodes, used for biceps and forearms; the chest's shape from the old zoxel's
  chest data
- Colour combos: the head a different colour, picked from a lookup table when placing
- Export a character (mesh and bones) to Blender to make animations, and import them back

# Physics and Movement
- Faster flying (check the fly perf tests after: they fly at a set speed)
- Dust particles: jumping, landing, and little puffs walking on dirt
- Raycasts against a character's rotated voxels, as grass does, keeping the bounds as a sweep pass first
- Tumbling: rotational physics from collisions, cubes tip, rock and roll on their own (see doc/tech/physics.md)
	- for cube particles, dropped items, knocked over things, so they land and settle realistically
	- terrain collision pushes out and bounces but never makes spin, Rolling3D only spins like a ball
	- contact point: where the body touches the voxel face (lowest corner / face of the rotated box)
	- push out at an off centre point = torque, spin += (r x impulse) / inertia, as Alpha3D or straight into Omega3D
	- inertia per body: a box's from its Bounds3D and mass (new component, i.e. Inertia3D or Mass), opt in tag (Tumbles3D?)
	- collide the rotated box (its corners), not float4_rotate_bounds' grown AABB, or it bobs as it turns
	- friction at the contact point: sliding turns into rolling, so a sliding cube tips over its front edge
	- rest / sleep: settle flat on a face and stop jittering (helps the character shake bug too, bugs.md)
	- tests, like terrain_collisions: a cube pushed over an edge falls off rotating, a sliding cube tips,
	  a dropped tilted cube lands flat, a resting cube stays still, all at _10fps / _30fps too
- Gravity fields (terrain/gravity, 2026-11-23), more:
	- particles and water flow pulled by the field too, driven top down (from the chunk's field to what's in it, not
	  each particle looking it up) so it scales
	- npcs turning toward a target (ai rotate_towards) and the third person camera along a character's up
	- a test of walking on a wall (sideways gravity, a player's controls: only a ceiling's flip is tested)
	- dropped items, pickups and npcs with TerrainGravity (npcs have it: characters), check they cope
	- a sound for a gravity cube switched on, and its model showing which way it pulls (an arrow, the core's side)
	- terrain faces against a block vox that fills its block (a gravity cube) culled: drawn now, hidden inside it
	- a test that a cube saved switched on flips gravity again once loaded (the load's VoxelNodeDirty rebuilds it)

# Combat, Skills and Stats
- Gear stats in tooltips: i.e. a +5 movement speed item, its stat as a line in its tooltip
- General damage and defence stats (DamageStat, DefenceStat) with Physical and Magical tags; auras and projectiles
  deal magical damage
- Projectiles destroyed when they hit a character (the way pickups are)
- A simple skill tree: hold a skill's unlock button to unlock it, with a screen shake and particles; a new game
  starts with 3 skills, to try each combat style
- Low health: the camera's view shrinks more (a camera property)
- A red screen overlay when you're hit
- Particles: destruction, skeletons dying, bleeding
- Attributes raise base stats as they go up; vitality raises health
- Particles round a character equipping gear (a buff)
- Debuffs scale with their skill's level: a debuff links its Skill, its Damage and Rate scaled by that skill's
  level (the realm's burn and poison are the base, skills/fun/on_hit.c)
- A countdown on screen while waiting to respawn (respawn_time, players/sys/state.c)
- Slime difficulty, after level 1 slimes were made weaker:
	- they're hard to hit
	- curve difficulty by stats, scaled by level too (speed and intelligence are, 2026-11-23)
	- npcs wander at the prefab's speed till their first battle (their speed stat is read as their behaviour changes)
	- the tentacle stops at other characters on its way too (blocks stop it now)

# Items and Placing
- A rare item (head2 rare): a purple frame in its slot, a "Rare" line in its tooltip, 2D sparkles over its icon
  (like a shiny); then rarity on every item, framed by it
- The placement gizmo shows more when placing several blocks; a 3D cube gizmo where a held block would go
- Crafting (not implemented): recipes and a working crafting ui
	- built from the ui modules, adding what they lack; the normal item ui, no crafting user references
	- a recipe links its items; can a flecs link carry a quantity (9 dirt make one super dirt)?
	- a dirt recipe for a bed: 3 dirt along the bottom, 2 on the middle of the sides (a 3x3 grid, 9 slots and an
	  output); taking the bed from the output uses the ingredients
- Placing animates its voxels: the block's voxels spawn in as fading particles, and a better placing sound
- Chickens drop chicken heads (5%), held in hand as a vox item
- A drop item button
- Vox model items in the world: flowers drop as theirs
- Held items: the model spawned as the character's child when the action switches
- New items wait a moment before they can be picked up
- An item's count goes up as its world item reaches you, not when it's picked up
- A pickup event to hook systems onto: picking up a body item dirties the body
- Placing: the position locked from the click, the camera turning slower while locked
- Grass particles take the grass block's colour

# Quests and Dialogue
- The starting quest (find a town) tracked from the start, rewarded with a coin (a coin model)
- A quest to craft a bed: the npc tells you how (the bed recipe, Items)
- Direction at the start: a player feels lost. An npc that sees a new player comes up, talks to them and gives the
  town starter quest (a tag on the player for npcs to find)
- A cookie collector quest: collect 5 cookies, rewarded with a top hat (+3 strength, +2 agility)
- Quest hand in rewards: 20 xp, more cookies, particles
- Long dialogue lines (not high priority): cut with ... now (text_truncate); show them in parts (Next shows the rest,
  the window animating between them), or scale the text to fit
- Dialogue choices: a conditional dialogue node, reply options in the games' dialogues, the footer grows to fit them;
  a hand in node with two answers (QuestDoneLink, QuestActiveLink)
- 10% of Boney npcs have a quest to give; the dialogue changes without one
- A quest accept ui between dialogue lines
- Tracked quests stacked in a list
- Quest markers from nearby characters: npcs track NearbyCharacters, a marker spawned by each nearby player's quest
  state with that quest, linked to that player, updated as it changes
- Quest overlays set from tracking when the datagrid spawns
- A text speed option: 1, 2, 3 (default 2)
- Escape closes the dialogue
- Dialogue generation: greetings and sentences from each npc's personality type
- Dialogue look: more contrast, a solid background; black bars sliding in from the top and bottom (instead of the
  fade); it fades in as you come near (within a chunk); a little animated cube over npcs you can talk to,
  animating more while talking
- Talking: aim the view down at small npcs (slimes, chickens) and at the npc's head, the dialogue above them; the
  talk distance 1 block shorter

# UI and Huds
- Sliders and scrollbars: click the track to jump there; sliders on integers snap to them on release, and show
  their points with little arrows
- The ui scale setting applies as you drag it. Needs a design call first: a live resize ends the slider drag;
  ui_settings_on_dirty sets ui_scale, read only by uis spawned after. Then respawn or re-layout the scale
  dependent uis, from src/ui/sys/settings.c
- More options in the pause menu (return, exit game), with tests: they regress, test them in game too
- Textures from blueprints, as models are: frames, icons and others as nodes, for reuse
- A slider's text at depth 5 while sliding
- A float Size2 on ui elements, for mesh resizing
- A stats panel on the taskbar, with its header and window
- Pause: a blacked out screen that blocks clicks on other uis and closes the game uis; game uis behind a blur
- Game uis in the realm's colours, so play feels apart from the main menu
- Button highlights: their own HighlightColor and outline colour, lerped to, not just brightness
- A smaller close button: a square with a circle pattern, an icon instead of the X
- Glyphs for keys and buttons
- Loading screen: a cancel button, the count of chunks loaded
- A confirm screen before deleting a realm (huds/eve/realm_load.c has a TODO for it)
- A log at the bottom left: new lines fade out, a line on level up; a log window in the game menu with older lines
  (game_log keeps none yet)
- An item's quantity label as the icon's child, held by the mouse too
- Tooltips on empty part slot frames
- A selected icon's frame outline updated; a selected text option's glyph colours
- The build's version and date at the main menu's bottom right
- A label top left over the stats: the selected block or npc
- A generated mouse cursor texture (an arrow)
- Windows: a maximize button on the map's header, a resize grabber at the corner

# Map
- Markers on the map and minimap (player markers are in, maps/sys/marker.c):
	- npcs: peaceful, hostile, quest givers
	- quest states: ! a new quest, ? hand in
	- a town at the minimap's edge with a town icon, hinting where to go (edge markers for important things)
- A mask round the map
- Only changed pieces update, not the whole map; the map texture apart (spawned with the map, a tunk's child,
  disabled while its ui is closed, updated as its chunks change)
- Zoom: + and - buttons on the header, and the scroll wheel (MapZoom exists)
- Fog of war: chunks the player explored; a region's explored share, and its name
- Opening the map fades it in from the player, a piece at a time
- Town names over towns
- Heights blended into the voxel colours, for a mappier look
- A compass showing north

# Rendering, Lights and Cameras
- Clouds a bit lighter
- Dust particles floating round the terrain (Ergo Proxy, dystopian vibes)
- Vulkan (handover: [tech/vulkan.md](tech/vulkan.md)): every part of [plans/vulkan.md](plans/vulkan.md) is in; untried
  on a real android phone: rotation, restore and particle size (largePoints)
- A more natural walking camera: animate the head and body better, a tremble in the gait (think Resident Evil)
- Trail particles (like Unity's)
- Rain: instanced transparent cube drops from the sky that flatten (y scale) as they hit the terrain, generated drop
  sounds in 3D that feel like rain, grey and many more clouds
- Cloud voxes drifting through the sky, transparent
- Night: hostile undead npcs spawn at night (day and night is in, src/sky/fun/sun.c)
- Mirrors: a mirror block or surface shows the world reflected (see [tech/cameras.md](tech/cameras.md))
	- a render camera per mirror, its view the player's camera reflected through the mirror's plane, drawn to the
	  mirror's texture; an oblique near plane at the mirror so nothing behind it draws
	- needs camera draw order (mirror cameras before the main one) and culling masks (the player's own body hidden
	  from its first person camera but seen in mirrors)
	- only render mirrors in view and near, at a lower resolution, skip them when off screen (Disabled)
	- tst: a mirror in front of a coloured cube, the screenshot shows the cube flipped
- Portals: two linked surfaces, each shows the world from the other, walking through one moves you to the other
	- like a mirror: a render camera per portal, the player's camera moved by the portal pair's transform (in one,
	  out the other), clipped at the exit portal's plane
	- crossing: physics moves the character and its velocity through the pair's transform, the camera with it
	  (no frame showing the wrong side)
	- recursion (a portal seen through a portal) limited to a depth or a flat colour past it
	- portals between realms or dungeons later: the other side's chunks streamed around the exit
	- tst: a portal pair, the view through the entry matches a camera at the exit; a character walked through comes
	  out the exit facing the same way relative to it
- A slight directional light over the AO on coloured voxes
- Texture outlines as a separate mask texture (0 or 1), so outlines are easier to change; a mask in the generation
  data to put different materials on frames
- Character draw distance apart from the block draw distance, in settings
- Post processing sliders: noise and vignette, down to off
- Nicer fog
- Custom materials and shaders easier to add (components found from the shader file?)
- Glow tilemap: a block's glow per pixel, the tilemap's alpha (or a second map beside it) a texel's glow, i.e. a
  glow stone's veins or lava's cracks glowing and the rest plain; now BlockGlow is one strength for the whole face
  (doc/plans/hdr.md A3.1), and a baked block model's palette glow (ColorGlows) is lost in the tilemap
- Glowing eyes that animate: eye colours glow (ColorGlows, doc/tech/rendering.md) and pulse or flare (anger, magic,
  night); combine_vox_system merges palettes by colour, it needs to carry their glows (and keep a glowing and a
  plain colour apart)
- Gravity cores glow: a blueprint node setting a palette colour's glow (models/ins/block_blueprint.c), kept through
  its animation frames' models
- Outlines in xr: its eyes draw straight to their swapchains (xr/fun/eye_render.c), they need a render target with
  depth and mask and the pass before the swapchain; the setting shows greyed (unsupported) there till then
- Experiment: the outline pass on terrain too (blocks have outlines baked into their textures now), see if it reads
  better or replaces them (doc/plans/outlines.md)

# Gizmos, Debug and Tools
- A skeletons gizmo in the "gizmos" ui: toggle the bones, their transparency, a face view to debug the meshes; F6
  toggles the bone debugs
- A mode showing block ids in item tooltips
- Gizmos: towns, houses, player respawn points, regions (their bounds, a big X through each)
- Chunk debugging:
	- an X drawn in a chunk once its mesh builds
	- lines at a chunk as things happen to it (a ChunkBeamDebugger entity): its voxels updated, its lights, its
	  render depth
	- a chunk visualization in gizmos (replacing the removed `ChunkDebugger`): the selected chunk's bounds and
	  position, NodeDepth, RenderDepth, ActiveDepth and its generation, lod, light and mesh state; its six neighbour
	  links and border faces coloured for missing, extra or internal and mixed lod faces; reusing the editor's
	  selection and gizmo drawing, debug only and cheap when off, with a screenshot fixture
	- select it: press F while aiming at a chunk to open a chunk ui with all its info (its verts, states), with a
	  close button
- Hotkeys made easy: zox_on_key_pressed(key_z, test_thingo)
- Delete all saves, from the test window
- Click a SoundData to play it
- Profiler: exact frames; the max system time as a red graph over the regular one; plot lines at a set value, scaled
  to the frame's max, several curves (frame time behind, system time in front)
- Terrain depth in the debug options
- A position debugger: a position's curve over time (a Y chart) to steady physics; a character shakes grounded,
  and falls through the ground loading with unstuck off

# Editor
- Inspector groups: labelled sections (name, parent, children, components, tags, pairs), children foldable;
  later components grouped by their module
- File window grid view: folders and files as icon tiles in a grid (like most file viewers), a toggle with the list
  view it has now
- Editor play controls (doc/plans/editor.md): a play / pause toggle and a stop button
- Editor docks: stacking several windows on one side (split it), then an editor option for what a drop on a
  taken side does: swap (the default now) or stack
- Hierarchy rows indented instead of prefixed with "-"
- Edit mode: no main menu, canvas lines showing the edges (blue)
- Much higher text contrast: black and white
- Click a TextureData label to open a texture window, MeshIndicies or MeshVertices to open a mesh window
- A smaller game viewport with the editor's buttons as docked icons round it, like gizmos
- A statistics overlay: counts of many things
- From the old editor notes:
	- a model inspector for blocks, characters and items; a resources viewer (io folders and their loaded files)
	- a node graph ui: nodes and connections; a function logging a blueprint's nodes
	- TextureData shown in the inspector's label; a component element for lists (MeshIndicies..) in a folded group
	- an editor style function: window colour, font sizes, element and header font colours and outlines
	- a tag filter dropdown on the hierarchy's header (Block, Item, Stat..)
	- a horizontal scrollbar
	- a test key for keyboard navigation mode

# Inputs
- A player's target window: the last one selected
- Button mapping: a module the player systems read actions from, and an options tab binding each key to an input
  slot
- Gamepads:
	- the tooltip at the screen's top right when the finger is off the ui
	- vibration, a rumble when hit
	- RB and LB switch between the game menu's uis
	- navigating the options menu scrolls it down
- Touchscreen: the jump button held (ClickingEvent, not ClickEvent), active while held
- Input prompts for new characters (less than a day old), by device, i.e. "X to Talk" at the bottom right

# Saves, Realms and Game States
- Export and import game data (saves, settings), on android too: a new signing key or a reinstall wipes the app's
  data, so players need a way to keep their saves
- Characters' saves: only what changed from their base, cheap on disk, with a stress test; dirty flagged and fast
  enough for thousands of npcs, everything users can change (items, levels), future proof. A doc/plans doc first
  (doc/plans/saves.md is the draft)
- Save and load the player with the realm: its items (inventory, gear, actionbar), stats (levels, health,
  experience), skills, quests and body parts, so a continued game has what it had
	- by entity, not ids: save what each item or stat is (its realm item's name or seed), relink on load
	- tst: play, change items and stats, save, continue, everything matches
- The realm's blocks and data saved, so updates don't break old realms
- The realm clock, later: animations, the world (sky, doors), timers and particles on the realm's time
  (doc/plans/realm_clock.md)

# Local Coop
- The second camera only in game, for the second player (and its inputs)

# Networking
Rooms on the lan, how they work: [engine/networking.md](engine/networking.md), done so far:
[plans/networking.md](plans/networking.md). In order, towards playing a whole game together. Each in the net/ sub
module of the module that owns it, with a two process test (network_pair) where it crosses machines.
- Load the host's chunks: a client asks for the chunks the host has edited or saved (Edited, its chunk files), the
  host sends their octrees (and block datas, actives) in pieces, reliably; the client uses them instead of generating
	- a saved realm hosted later: its edits from before are in its files, not the room's edit log (chunks3/net)
	- the block table's hash in the welcome: a client with other blocks (or other block indexes) doesn't join
- Block activations (doors, gravity cubes) shared as edits are, once they're on a queue (refactors.md)
- Leaving: a client told the host closed the room or was lost (a toast), back to the main menu; the host told who
  joined and left
- Peers' bodies: their names over them, fading in and out, their poses streamed (crouch, swing, what they hold)
- Chat: messages are reliable already (zox_packet_msg), a box to type in and a log to read them
- The realm's time and weather from the host (ClockTime), so day and night match
- Npcs from the host: spawned, moved and removed by it near any player, streamed to clients (who spawn none)
- Combat through the host: hits on npcs and players sent to it, health and deaths back, respawns
- Items through the host: drops and pickups decided by it (one player gets a drop), crafting and inventories stay
  each player's
- Skills and projectiles: their casts sent, their effects shown on every machine
- A client's character saved: where it was and what it carried in the host's realm (on the client, by the room's id,
  or on the host)
- A player joining a game in play: sent its npcs, drops and time, not just its edits
- Checks on what clients send: edits in reach, blocks that exist, a rate limit
- Rooms past the lan: join by an address, a relay or hole punching, room passwords, a player limit
- Bandwidth: transforms quantized and only when changed, only what's near each player (interest), batched packets
- Tests: a packet loss flag (drop a share of datagrams, reliable packets still arrive), three processes

# Args
Design and examples are in [Engine arguments and terminal commands](tech/args.md).
- Finish the terminal HUD: a vertical scroll area and scrollbar for its logs, long output wrapped in the log's view
- After the keyboard input refactor: the terminal test drives the physical key binding and checks gameplay input is
  captured and looked up across realm changes (`terminal_args` covers app ownership, help, reply isolation,
  scrollback, Fog validation, rendering and persistence; `options_tabs` the migrated Options link)

# Devops
- Github actions: more targets in .github/workflows/build.yml (see doc/engine/devops.md): web, and a versioned
  release when a v* tag is pushed
- Codeberg: all the builds there (.forgejo/workflows/build.yml builds linux x64 vulkan and windows, copies the rest
  from github), see doc/engine/devops.md Todo

# Platforms
- A glut build: glut spawns the window, every sdl call we use wrapped for it

# XR
- XR on vulkan: openxr has it (XR_KHR_vulkan_enable2), our xr code is gl es (egl context, gl swapchain images,
  src/xr/openxr): a vulkan session and its swapchain images as the vulkan module's render targets; android.sh
  --xr --vulkan errors until then
- 3D raycasting uis: rays from the hands (the controllers' aim poses, their pointer zevices) at 3D uis (canvas3
  panels, the 3D windows), hovered, clicked and dragged as a mouse's are, a ray drawn from each hand; tooltips on
  hover; then a 3D window's close button
- XR body, what's left (xr/fun/body.c): confirm on a headset
- XR scale: the voxel character is about 1m tall, the player's real arms and height aren't: controllers sit out of
  the character's arm reach (its arms point at them, straight). Scale the tracking space to the character (the
  world feels bigger), or the hands' offsets from the head by its arm length, or the character to the player
- XR turning option in settings: smooth (the default, the right stick turns the body left and right) or snap turns
  (smooth turns sicken some players)
- Punch in VR as a motion (inspired by Sword Art Online): the player's hands always drive the body's arms
  (xr/fun/hands.c, the body has to match the real hands or it disorientates); the punch skill only shows the
  movement (a ghost of the arm's ik path, bones/ik/sys/swing.c, dat/swings.c) and scores the real hand's path
  against it over its swing time: a close match does extra damage
- Android build of src/xr (not compiled since the cleanup, no NDK on the board); on a headset: the projection's
  flipped y with glFrontFace(GL_CW), and the mixed pose handed to OpenXR (doc/plans/xr.md)

# Tests
- CI: build the debug test binary once and upload it with its runtime files; all eight shards download that artifact
  and run with `--nobuild`, instead of each spending a minute or two compiling the same binary
- Small fixtures still needed for game soaks that were moved without a matching refactor (these are follow-up coverage,
  not completed optimizations):
  - `highways`: deterministic town/region links from every gate, without procedural region selection
  - `lakes`: lake bowls and water levels from hand-built height maps, without a generated world
  - `home_glow`: a generated home's roof glow placement together with the room's light (not just glow lighting alone)
  - `town_furniture`: generated home furniture placement rules and variants (not just multi-block geometry)
  - `menu_flow`: the complete menu lifecycle without starting and ending two full realms
  - `npcs_after_load`: loaded npc spawn zones and their characters, without streaming a distant wild area
  - `navigator_inventory`, `coop_navigator`, `coop_respawn_navigator`: the shared navigator, tooltip and respawn checks
    with direct canvases, including the second viewport, without a full game
  - `continue_game`: save/continue state without a complete game startup
  - `coop_pause`: two-player pause/resume state without a full realm
  - `split_screen_huds`: two direct canvases and their cameras, without a complete coop game
  - `touch_play`: touch-driven action selection and movement without a full realm
  - `xr_navigator`: the simulated XR navigator and viewport, without a full game
  - `network_pair`: direct host/client transform and placement checks without the long network soak
- Core allocated-component stress: extend arrayd_moves and queue_moves with more component combinations, payload
  sizes and table shapes, measuring Flecs' retained tables apart from leaked payloads. Allocation regression tests
  stay in core, not spawning high module game objects to measure them
- Character lifecycle: spawn a few characters, wait for BodyDirty to end and their skeleton meshes to be ready,
  delete them and check their descendants and gpu objects are cleaned up. No heap threshold: the core move tests
  own allocation regressions, this one the character hierarchy's lifecycle
- Streaming between chunks, reusable to measure its speed
- Wave function collapse
- Spawning a humanoid npc
- Items: a world item spawned to pick up, and the picked up item checked
- Dialogue text: each new letter's scale animated 0, 1.2, 1 over 3 frames; the glitchy first letter (likely its
  spawn) gone
- More ui tests, tabs too (simple and reusable)
- Models: every realm model spawned, in a grid; the model test swaps to a variant every 5 seconds to show them; a
  simple test spawning a vox mesh alone (by an entity reference); a mesh viewer ui from a chunk's data
- Characters: every kind spawned in a grid
- Editor tests: the ui shows the data as it updates
- A stress test with 100k terrain chunks, to try fewer states: a byte component (even one generate state in core)
  instead of event tags added and removed. The tags fragment tables (each new table runs ~380 observers, 20k to 40k
  moves a flight) but they let systems skip idle chunks entirely; a byte means every system checks 100k idle
  chunks every frame, so idle frame time may go up. Measure both at the high end (idle frame time with 100k chunks
  loaded, and flying) before changing anything (the user, 2026-11-15; numbers so far in refactors.md, Optimizations)
- Flecs tables in game: a test of their total (fewer tables, faster queries), in the src tst module over the engine
- Pipeline sync points checked
- Binary size: tst binary_size logs it, a budget by zox_tst_binary_mb (logs only till a number is picked)
	- needs: a budget from the user; check the release build (bsh/build.sh, no --debug) carries no test code
	- try to reduce it, proposing bigger changes first
- Node and model tests
- `--nohud` for screenshot tests (the hud hidden), and a clear sky view (the player lifted, its body hidden: the
  camera in its head sees its hat looking up); then add tst sky_clouds (written, not added)
- Lights settle: after a block changes, its light finishes spreading within a few frames
- tst model_variants: one model from 16 realm seeds, screenshotted in a 4x4 grid of viewports, so similar objects
  can be made to vary more (every realm should feel unique)
	- like tst model_views (src/models/tst/model_views.c): realms generated one after another, a copy of the model's
	  mesh from each, a camera per cell filtered to its copy (CameraFilter, CameraRenderer), gray, --1080p
	- checks every cell drew, logs a variety score (pairs of cells that look different), fails if most look the same
	- bash bsh/variants.sh <name> -> tst/variants/<name>.png, like bsh/model.sh
- Spawning a terrain chunk, as a test function
- Animated text
- Numbers that impress for readme.md: a test measuring the engine's capacity
- `bash bsh/test.sh <name>`: finds the test in the modules' tst folders, compiles that file with zoxel's src and
  flecs, outputs a test to run
- 2D rendering tests

# New
New modules and features, each its own module.

## Quadpeds
- A four legged skeleton and a wolf npc: new body parts and animations, a head generated differently to the
  humanoid ones, a tail (more bones per part later, the same simple methods for now); polish the blueprint system
  body parts use

## Turrets
- Placeable items, like a minivox, of two entities: a base vox model and a cannon model
- The cannon aims at nearby targets and shoots projectiles; instanced rendering

## Crafting
- Crafting with slots: an output slot to pick up from only, its item updated as the other slots change, matched to
  recipe data

## Pets
- Mr penguin: a penguin module, a penguin on the taskbar, a render scene of him with 3 buttons to change his hat

## Genetics
- DNA per unique npc (an array of bytes), linked in its body parts too: its seed, so all its parts use it
- A population per region, with data for its whole count
- Npcs breed, crossing their dna for their kids

## Affection
- Npcs have affection or hostility for others: it shifts clan alignment and raises the chance of breeding

# Whimsy
- An "unknown" debuff: the npc shifts between resolutions
- An npc from the void dimension: its death animation lowers its resolution
- An npc that dies when you talk to it (a death node in dialogue)
- Cracked bricks: a weaker brick, 1 in 8 of a wall's
- Two windows dragged at once with two fingers
- A mushroom thrown on the ground that does disease damage to the npc it hits
- Jingles: a few sounds in sequence, spawned from events like sounds (a new ui opening..)
- Stress test mode: a slime that multiplies and dies fast

# Future
Bigger ideas for later.
- From the Unity version's list, not built yet: chests (storage), shields, planets, merchant npcs, monsters
  respawning, a more animated main menu

## Alien Languages
- npcs speak their own languages, not english, for the alien world feeling (like Hyper Light Drifter)
	- the dialogue box is a translator, what they say is translated, not spoken
	- major cities speak a common tongue, the wilds their own languages
- each language its own sounds: a set of phonemes, syllable shapes and rhythm
	- voices already babble syllables (sounds/bop/voice.c, dialogues/fun/voice.c)
	- a language could pick which consonants and vowels it uses, and how syllables are built (cv, cvc, ccv)
	- the babble would follow the language, not the english letters
- the translator could be imperfect: untranslated words shown in glyphs, learning a language translates more

## Multi Chunk Models
- if models grow past what a frame can mesh (a depth 5 mesh is ~5ms): models split into chunks, like Teardown
	- cap a model chunk at depth 4 (16^3), bigger models are several chunks
	- each chunk meshes on its own, so the mesh budget splits a model across frames
	- an edit only rebuilds its chunk, how chunked voxel engines keep rebuilds small
	- bones / skeleton meshes per chunk, lods per chunk

# Zixel
- A tilemap (chunks2): a mesh from its solid tiles, textured
- Smooth terrain meshes by 2D marching squares
- Grass painted over soils
- A simple main menu: play and exit
- The start cube only in zoxel (spawned from its boot event)
