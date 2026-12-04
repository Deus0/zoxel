# Todo

# Notes
- New features, by module (play test notes first in each). Done items move to [done.md](done.md).
- Bugs and failing tests are in [bugs.md](bugs.md), refactors and optimizations in [refactors.md](refactors.md).
- Also see: [New](#new) (new modules and features), [Whimsy](#whimsy), [Future](#future) (bigger ideas),
  [gdd/caves.md](gdd/caves.md) (caves design)

# Dropbox (Sort These)
-x Make level 1 slimes weaker
	- theyre hard to hit atm
	- curve difficulty by stats, which should be scaled by level too (speed and intelligence are, 2026-11-23)
	- npcs wander at the prefab's speed till their first battle (their speed stat is read as their behaviour changes)
	- tentacle: stop at other characters on its way too (blocks stop it now)
- Add a female humanoid
- rework color picking, centralize in realm, give themes, color entities
	- pick themes per realm
	- color entities
	- assign colors to blocks
- Fade in terrain chunks
- Fade between chunk meshes
-x Light up character models like block voxes
- Glow tilemap (later, details): a block's glow per pixel, the tilemap's alpha (or a second map beside it) a texel's
  glow, i.e. a glow stone's veins or lava's cracks glowing and the rest plain; now BlockGlow is one strength for the
  whole face (doc/plans/hdr.md A3.1), and a baked block model's palette glow (ColorGlows) is lost in the tilemap
- Glowing eyes that animate: eye colours glow (ColorGlows, doc/tech/rendering.md) and pulse or flare (anger, magic,
  night); combine_vox_system merges palettes by colour, it needs to carry their glows (and keep a glowing and a plain
  colour apart)
- Gravity cores glow: a blueprint node setting a palette colour's glow (models/ins/block_blueprint.c), kept through
  its animation frames' models
-x Outline Rendering on Vox Models, dark outline (doc/plans/outlines.md)
- outlines in xr: its eyes draw straight to their swapchains (xr/fun/eye_render.c), they need a render target with
  depth and mask and the pass before the swapchain; the setting shows greyed (unsupported) there till then
- experiment: the outline pass on terrain too (blocks have outlines baked into their textures now), see if it reads
  better or replaces them (doc/plans/outlines.md)
-x Day Night Cycle
- Use waveform collapse on the slime model, like pengus and chooks, slems
	- make original one of the variants
	- reuse same blueprint for all 3, just give different inputs on the waveform collapse node
	- this requires blueprint variables, which get set per process, a more generic way to give input data to nodegraphs
	- remember to keep all this in architectural constraints
- Add loading screen info, underneat 'Loading\n[1/299] Nearby Tunks Loaded'

- Gravity fields (terrain/gravity, 2026-11-23), more:
	- particles and water flow pulled by the field too, driven top down (from the chunk's field to what's in it, not
	  each particle looking it up) so it scales
	- npcs turning toward a target (ai rotate_towards) and the third person camera along a character's up
	- a test of walking on a wall (sideways gravity, a player's controls: only a ceiling's flip is tested)
	- dropped items, pickups and npcs with TerrainGravity (npcs have it: characters), check they cope
	- a sound for a gravity cube switched on, and its model showing which way it pulls (an arrow, the core's side)
	- terrain faces against a block vox that fills its block (a gravity cube) culled: drawn now, hidden inside it
	- a test that a cube saved switched on flips gravity again once loaded (the load's VoxelNodeDirty rebuilds it)

- Power (doc/tech/blocks.md, ActiveOctree): manawires, power generator blocks, a PowerOctree beside the ActiveOctree
  (worked out and not saved, as light), power spread from generators through wires, doors, lamps and gravity cubes
  switched by it; coarse lod reads a parent's max

# Sounds and Music
- different music per biome too
- add synths instruments
- add battle music, when in combat, sped up, pump blood
- Add synth instruments (or padsynth?), think metroid prime, i really love that sound track
- Add harmonica, like zelda OOT, they have it in song of storms, or accordion? idk
- Make a second song, play in town, thats based off song of storm, a bit more cheerie, but a bit eerie
- Make a third battle track, using synths, inspired by metroid prime theme song
- Musicians' mistakes: niow and then a wrong note (a neighbour), quickly corrected, a little out of time
	- in perform_song, tst music_compose allows them (it checks every note is in key)
	- noise and detuning added to a note after it's made, per instrument entity
- Add damage and sound if you land strongly
- Change music track when dialogue starts too

# Terrain and Chunks
- Water in the world (the block, its rippling texture and blended meshes are in, tst water_block)
	- (done: a sea at 18, lakes in bowls, doc/tech/water.md) rivers later
	- (done: flowing with levels, thinner as it spreads, drains, doc/tech/water.md Flowing)
	- play test water levels: dig by a lake, pour water down a hill, take a source away (does it look right as it
	  drains? the falling column's sides)
	- (done: swimming, the blue view under it, muffled sounds, meshes far to near: tst swim, chunk_order)
	- play test swimming: sinking speed, the stroke up, climbing out onto a shore, the underwater fog's thickness
- Add material + system for Fading chunks in
	- Tag then Remove tag after faded for TransparentRendering
- After it works, lets fade between the lod meshes
	- handle interupts so it can fade the other direction again
- if our body is overlapping chunk edges, we shouldnt update the chunk streaming, wait until its not overlapping
- Flag if chunk has file, then progressively load the contents per LOD level
- Can we give each chunk a seed
	- then use seed for spawning npcs so it spawns the same every time
- make it fade between lod chunks instead of instance switch, so its less jarring visually

# Generation, Biomes and Regions
- Population: more info per tunk (who lives there, counts), a level per region (like Trove), regions harder the
  further from the origin (world scale to decide)
- More natural mountains
- grass and mushroom placement doesnt feel natural enough i think
- place a dungeon 'zone' in the game (zone can be what mountain and towns are)
	- spawns a dungeon core there
	- slowly builds over time
- let dungeon entity exist if its inside region of SimulationLod = 0 (so where player is and ones next to that)
- Structures across chunks: trees stay in their tunk by design (cells line up with tunks), their trunks and
  canopies cross chunks vertically fine (tst vegetation_across), but anything bigger than a cell (big trees,
  ruins, houses) needs planning before chunks draw it: place it in its region (regions/fun/place.c), each chunk
  draws the voxels of the structures overlapping it, like towns into tunks (regions/fun/tunk.c)
- --findtree: the player character walks to the nearest tree on its own, using the npc ai controller code (move to
  a target), so npcs can use it too (find a tree, a home, food), and a test can watch it get there
- Caves (design in doc/gdd/caves.md): 3D noise first (and its test), then cheese and spaghetti carving, then worms
  planned by regions
- Biomes could use their climate: hot ones drier blocks, cold ones snow on top, moisture for vegetation density
- Tune zox_biome_blend (climate distance a blend fades over) by eye in game, 0.035 now
- Use Realm Seed + region positions to set Region Seeds
- Use Region Seeds to generate mountain dat
- base biome color on prior biomes so it stands out too
- Create a biomemap at the region level that helps coordinate
- Regions
	- destroy regions
	- Region lods
	- region town/mountain links
- Add lookouts around map - just big ole scary towers
- Create a fullscreen ui scroll view, render textures, of spinning vox models
	- each one will be a part of a population
	- population breeds based on rules
	- the final population becomes the biome blocks

# Towns
- play test: make towns feel more natural (less grid like)
- windows in homes, a transparent block that light passes through, only in some home types
- Towns: an age level, older towns are flatter (heights), bigger, with more buildings
- Homes: tilted foundations for poor npcs (homes stand level now)
- Homes: keep their door steps clear of neighbours (two homes close by, steps meet the other's levelled ground)
- Regions as top level data (2026-11-22):
	- Regions unload like tunks (they stay once spawned now), spawned 2 regions round the streamer (now: the 3 x 3 round
	  each streamed tunk's region, for highways), with lod levels like tunks
	- Tunks drawn before a region 2 away came see none of its towns (highways at the stream's edge can differ)
- Town walls more organic (2026-11-22): the wall is a rounded rect with a little noise now (fun/town.c town_shape),
  still reads too regular. Next: grown from the seed, a blob of overlapping district rects (a core round the square,
  districts grown off it and each other), the wall the band in from its outside edge, the edge wobbled a block or two
  (town_shape_depth's API stays: homes, roads, lamps and the gate already use it)
- Roads and highways: bridges over water (a causeway now, the ground filled up to the water's top); highways cut
  round mountains by dropping nodes and links (a gap in the lattice), links could bend round instead;
  npcs walking them between towns; highways' lattice links are straight lines, a bend at a midpoint from noise
- street lamps: firefly particles round their heads (regular ones for now); a rounder model (think hollow knight)
- Multi room homes: inner walls splitting a home into rooms, doors between them, rooms sized by the home
- InTown for every character (in_town_system is players only now): town buffs, villagers knowing their town
- Towns: Average out heights between chunk neighbors
- Towns: Set Block Links inside Homes, for Home Floor, Roof, Wall, Door blocks
- Make homes built with different materials / Blocks
- Make Road from middle of town to gate
- Make Walls Thicker
- Make Town Gates more overhanggy
- Spawn / Respawn point should be in a Home - facing outward
- houses: add holes as windows (for now)

# Blocks
- play test: particles when you hit blocks (see new block destruction animations below)
- rotate a bed or door before placing it (a key or the wheel); placing turns it to your facing now (52d6d0b3d)
- multi blocks (beds, doors):
	- beds: sleeping lies you down, the eyes close, "Wake" stands you up (vodes/beds); play test it
		- the climb with the bones (ik): pushing up with the arms, a leg up onto the mattress
		- npcs sleep in their homes' beds (character_sleep / character_wake)
		- after day and night: sleeping skips the night, sets your respawn point to the bed, heals while asleep
	- play test doors (right click opens and closes them, vodes/doors): the swing's direction (to its back, away from
	  whoever placed it), the creak and the shut, walking through; it's passable as soon as it starts opening and
	  solid as soon as it starts closing (someone in the doorway is pushed out)
	- npcs open doors
- sway grass more when you walk through, and better foliage pass through sounds
- new block destruction animations 
    - make particles spew out of the block in the color of the mini voxels of the block
    - when hitting side of block, make popups come out that way
    - make popups better, curves, or maths magic, and color changing? idk exactly, make leet
- Implement a tall grass block model
	- support for linking a world model (minivox/blockvox) to multiple voxel links
	- add a second block, tall_grass
	- multi chunk support needed for vox models
- Make Grass Taller, 2-3 blocks tall sometimes
- Add strange names for blocks
	- just show label as Soil type of block
- For soil vox addition, while it digs down, use a random chance to alter the color?
- Improve Dirt Model
- Improve Wood Model
- Add Town Dirt Model - more like stone ish, rounded pebbles
- add variant models for more block voxes

# Models and Vox
- we should add in the wave form collapse for vox models, and generate hats off that, so they fit the heads (magic equipment in the story)
    - import the flower, make 8 variations from this, its seed, and wave form collapse
    - see how flowers use variant models - model groups  
- Create a chicken man head, similar to human one, red, white, or similar levels of color hue contrast, and a mohawk/father, beak, etc
	- be creative
	- use modelview test to iterate design of the blueprint
-x cookies need crumbes, we need a sprinkle node for this
- Node (Runner) Process Entity should shift the seed its using
- Add SetSizeNode with min max properties
	- min max get shifted depth to the depth of the model
	- this lets us use same blueprint for all slimes
	- This way we wont need float3 ratio in the model spawning too
- Add paint detail - clamp options - for tiny details
- Once its done, get ai to spawn chickens and cookies
- add spawn spots node that adds some variation
- Refactor Model Blueprints to vary size based on seed - set size node
- Vox Frames - different vox models we swap between
- make voxel item textures 2 pixels larger, one is outline, one is air
- Decay animation - converts a instanced vox to a unique
	- so we can remove parts at a time
- Reverse Decay
	- convert back to instanced at end of animation

# Characters and Npcs
- npcs in towns wear random hats (a third none), hats generated per realm with nodegraphs
- humanoids need more variation in town
- add female variant humanoids
- patrol paths for npcs, and routines (need time of day, the day night cycle)
- Add a sphere collider under npc
	- detect nearby characters
	- event useful when spawning/despawning name labels or markers
- Noticing (post mvp, close by is fine for now): npcs notice you more naturally, by hearing your footsteps (louder running, nearer) or seeing you in a
  vision cone (in front, in range, not behind walls); their glance (ai/sys/glance.c) and turning come after noticing
- Boneless npcs (slimes, critters) turn their body to a player they notice (rotate_towards), steady: rotate_towards'
  PD is underdamped (kP 4, kD 0.5), measure overshoot first; a tumble or hop fights stay_upright_system
- Npcs remember where they were and walk back home: a despawned npc returns at its home now (NpcHome, its seed),
  it should come back where it was and path home, needs A* pathfinding and pathing octrees (none yet)
	- pathing octrees: walkable space from the voxel octrees, coarse nodes for long paths
	- A* over them, npcs follow the path, wandering and returning home use it
- When Add/Remove body part
	- remove the associated item slots
	- refresh the body ui
	- keep same pose - camera position and head
- for body parts we can detatch:
	- add a tooltip detachable line
	- change frame color slightly to show
- Npc Item drops - should pick an item item randomly based on rarity of the body parts + inventory
	- it should not drop all items
	- player characters should still drop all loot though for chance to pick them up
- Npcs: Add Monster spawn zones for types - remove around towns
- Spawn NPCs based on spawn maps in tunks
- Spawn/Despawn npc labels when they enter near player
- if npc is being baited, by the player keep running around them
	- they can run away
- make some npcs attack you
- Make a AOE skill that npc can use when its low health
	- adds particles
- NPC RaycastRange add ActiveAction to NPCs - active_action_range_system
- NPC - Raycast Range should be Skill Range
- Pause NPCs when press escape
	- pause should pause the npcs too, cherrie wants dat
- Add death event for character
	- xp gain
	- sound spawn
- Handle player death by removing camera on death state
- debug npc voxel positions - porcupine style
	- shirts and shorts look too samey and need an art pass: more distinct silhouettes, trims and patterns, adding
	  blueprint model nodes if the current boxes/bevels/paint can't express them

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
- taller characters too <= 3 blocks, 2 wide, etc with bigger doors later for other races
- limbs in general need polish on the organic shape (shoulders poking clothes fixed: tst chest_weights)
-x IK on arms and legs, for more bending (a doc/tec doc first)
- shoulders poking out of shirt, maybe go over limbs again and give it a art pass
- Make equipment and body uis placed based on the body itself
    - dynamically place the slot uis
    - base on skeleton form
    - remember you could be a dog or a 8 armed being, just keep it dynamic
-x Improve head shape, needs to be more humanoid like
	-x it needs a neck part at bottom too
-x Improve chests too, it doesnt really connect the two parts
- Go over parts and slots
    - slots should be on the item itself, like chest can have a shirt slot, a backpack slot etc
    - when we remove foot, it should remove the shoe slot, and be removed from the ui
    - if we had shoe equiped, it should go to inventory or be dropped from the player character into the world
    - only gear can do this, but the parts, you need to remove the end of limbs first
- Animate ui for punch, overlay
- Disable Switching Action when one is active
- Global Cooldown When Switching
- Base Speed of swing off walk speed and state - WalkSpeed (byte based on max speed)
- Animations: Add Sine Scale on chest for breathing animation
- Animations: Sine Bob + rotate the World Items
- Footstep Prints on ground
- Body / Equip Tooltips
	- Add Slot Names to Body Parts + Equipment in tooltips
	- Add tooltip of slot type over empty slots
- Show unuseable slots as grayed out or something
- Add Cylinder Shape for Fill Nodes
- Add Neck Node for Headblueprint
- Use Cylinder for Bicep / Forearm Items
- Add Neck to head + chest blueprints
	- cylinder shape at bottom+top
- Designate a hand bone
	- Spawn Held Item onto handbone
- use chest shape data from zoxel for the chest
- handle color combos by making head a different color
	- uses lookup table when placing
- Body Part Tooltip
	- show PartLinks
	- show AttachLinks
- export character, mesh and bones, to blender so i can make animations
	- reimport animation back in

# Physics and Movement
- faster fly speed (check the fly perf tests after, they fly at a set speed)
- dust particles when you land on ground
- add little particles when you walk on dirt
- add rotated character per voxel selection for raycasts, similar to how we do for grass
	- keeping bounds as a sweep pass
- Add particles when you land
- Dust Particles for jumping and landing
- Add dust particles when we jump
- Add standard ground dust particles
- Tumbling: rotational physics from collisions, cubes tip, rock and roll on their own (see doc/tech/physics.md)
	- for cube particles, dropped items, knocked over things, so they land and settle realistically
	- terrain collision pushes out and bounces but never makes spin, Rolling3D only spins like a ball
	- contact point: where the body touches the voxel face (lowest corner / face of the rotated box)
	- push out at an off centre point = torque, spin += (r x impulse) / inertia, as Alpha3D or straight into Omega3D
	- inertia per body: a box's from its Bounds3D and mass (new component, i.e. Inertia3D or Mass), opt in tag (Tumbles3D?)
	- collide the rotated box (its corners), not float4_rotate_bounds' grown AABB, or it bobs as it turns
	- friction at the contact point: sliding turns into rolling, so a sliding cube tips over its front edge
	- rest / sleep: settle flat on a face and stop jittering (also helps the character shake bug above)
	- tests, like terrain_collisions: a cube pushed over an edge falls off rotating, a sliding cube tips,
	  a dropped tilted cube lands flat, a resting cube stays still, all at _10fps / _30fps too

# Combat, Skills and Stats
- add + 5 movement speed when its equiped
	- add movement speed stat
	- add a row of tooltip text on equipment for the stat when you view it
- We can just have a more general Damage/Defence type stats
	- With Physical and Magical tags
	- DamageStat, DefenceStat
- Link Aura to magial damage
- link projectile to magical damage too
- Projectiles get destroyed on hit characters (use same system as pickups)
- add a simple skilltree
	- with a skill to unlock button
	- click and hold it to unlock
	- screen shake and particles when unlock
- start game with 3 skills, so you can try the combat styles of the skill tree
- When low on damage - add more downscale on the camera
	- make it a camera property too
- Add red screen overlay when you are hit
- add destruction particles
- particles for skeleton death
- bleed effect
- When you have stat points, add + button on Attributes
- When attributes go up, increase base stats too!
- Vitality should increase health stat
- When equiping gear, add particles buff around character
- debuffs scale with their skill's level: a debuff links its Skill, its Damage and Rate scaled by that skill's level
  (the realm's burn and poison are the base, skills/fun/on_hit.c)
- Add countdown timer on respawn

# Items and Placing
- a rare item: head2 rare
    - a purple frame in its slot, a "Rare" line in its tooltip, 2D sparkles over its icon (like a shiny)
- placement gizmo for multiple block placement should show more
- a dirt recipe for a bed: 3 dirt along the bottom, 2 on the middle of the sides (a 3x3 grid, 9 slots and an output)
    - taking the bed from the output uses the ingredients
- crafting no implemented, add recipes and fix crafting ui
    - make use of ui modules, if it lacks features, add them so we can implement it
    - a recipe can link to items
    - not sure if flecs can also have say a quantity in its links, like we need 9 dirts to make one super dirt?
- Make placement animate voxels
    - using blocks voxel data (of original vox) spawn in, fade in particles
    - improve placement sound too
- Add 5% chance for chickens to drop them
- Drop item button
- Spawn Vox model items in hand
- Spawn Vox model items in world (flowers drop)
- Add Cookie Item
- Add chicken head item
- Vox Items - hold chicken head in hands
- spawn item model as child of character - when switch action
- Add a timer for new items to be picked up
- Event for pickup we can latch onto in system
	- trigger the body dirty if body item picked up
- Add different rarity on items and frame them differently
- Show a gizmo where block would be if holding block - 3D cube gizmo
- Animate particles fade in when placing over time
- Lock in place position from when clicked
	- Slow rotation of camera during lock
- set particle grass color to that of grass itself - block color

# Quests and Dialogue
- the starting quest (find a town) tracked from the start
- a coin model, given for the find town quest
- a quest to craft a bed, the npc tells you how (the bed recipe, Items)
- player feels no direction on start
	- have an npc target you, and come up to you, and talk to you, when you first spawn
	- you will have a tag for them to find you if they see you
	- they give you a town starter quest
- come back with cookies, still no cookie collector quest
- Dialogue (not high priority): a line too long for its box is cut with ... (text_truncate), show it in parts instead
  (Next shows the rest, the window animating between them), or scale its text to fit
- add dialogue node - conditional node (in nodes)
    - dialogue node choices
    - add some options for replies in the games dialogues
    - expand footer when there is options there
- add collect cookie quest
- add quest reward nodes, give the player a hat
- add + 3 strength and + 2 agility on the hat
- Add rewards on quest handin
	- Goal: Give 20 xp for handing in quest
	- Quest Rewards - More Cookies - Particles
- Collect 5 cookies for quest
	- Quest Reward: Top Hat
- 10% chance for Boney npc to have a quest to give
	- change dialogue if no quest
- Quest accept UI shows between dialogue
- stack tracked quests in a list like fashion
- Track NearbyCharacters on npcs for UI spawning
	- spawn new marker based on surrounding characters quest states
		- link marker to nearby player character
	- marker should set when player goes near npc, it should update based on quest
- set overlays based on quest tracking when we spawn datagrid
- Add a text speed option - 1, 2, 3 (default 2)
- Escape key should exit dialogue
- Dialogue Generation
	- Greetings
	- based sentence gen on their personality types
	- give each npc a personality type
- improve dialogue contrast, make the dialogue ui block background
- Aim down when speaking to slime/chicken etc
- Fade it in when you get closer to them, like within a chunk distance
- Reduce ai's dialogue distance a little
- Move NPC dialogue distance back 1 units
- Aim head at the npc when talking to them
	- making sure the dialogue is above them
- Black bars to animate from top and bottom when dialogue mode is dirty (remove the fade effect)
- Add little vox model above npc if you can talk to them - little cube that animates
	- Animate it more when talking to the npc
- Hand in Quest Node - linked to two answer
	- Dialogue Nodes: QuestDoneLink - QuestActiveLink

# UI and Huds
- click slider in between to move it there
    - like a normal slider ui
    - same with scrollbars
- ui sccale setting in settings should also set it as you set it
    - needs: a design call first (live resize ends the slider drag, ui_settings_on_dirty sets ui_scale, used by uis spawned after)
      then respawn the scale-dependent uis, or re-layout them, from src/ui/sys/settings.c
    - so you can immediately see results
- add options in the pause ui (return, exit game, make it seccond)
    - add options tests, they can regress, test in game too
- Textures from blueprints (like models): frames, icons and others written as nodes, for reuse
- set the slider text block depth [5] when sliding
- Slider UI to snap on integer points - when integer - on release
- for ui we should keep a Size2 property - real float - this is for the mesh resizing
- Add Stats panel to the taskbar and give header / window
- Pause UI to use blacked out screen, game ui to just use blur
	- block clicking on other uis
	- close game uis when opened
- Give game uis the realm colors so feels different to the main menu
- Use realm colors for UI
- Set UI hightlight color of buttons, and highlight outline colors
	- have it lerp there over time
- Use a HighlightColor - instead of just adjusting brightness
- Make close button smaller square with a circle pattern
	- the X is ugly there need icon
- Add Glyphs for Key/Buttons on UI
- Loading screen polish
	- with cancel button
	- show loading chunks count
- delete realm Confirm Screen
- Add Logs UI at bottom left
	- add a simple log, with the entry line fade out
	- log at bottom left
	- when level up add a line about it
- Add quantity label as child of icon - for mouse pickup too
- Add Tooltips to Empty Part Slot Frames
- Update frame texture outline when icon is selected!
- Selected Text option - update the Glyph Colors
- Add Version of build date to main menu bottom right
-x sort load games by latest played
-x Windows and headers: revamped texture generation, better frames, a bit more style
-x add tab options, sort by general, input, graphics, advanced
-x Add ui scale to settings
-x Seperate Pause UI from other Game UIs (Taskbar etc)
-x UI: Toast UI when you enter Town
-x Add Character Render Texture UI to show your character - mirror taskbar icon too
-x Status UI
	-x Test button first
	-x Spawn render texture
	-x Spawn render camera facing this
	-x Spawn characters mesh object (mesh clone)
-x Spawn Status UI + player model through the UI
-x Add mirror UI for viewing player model
-x Add fancier frames to the uis
-x Make the bars dissapear when not used
-x Spawn load text / ui during fade out / game event
	-x just show loading for now
-x Redo Realm Select UI
	-x add date in tooltip
	-x Sort latest to top
	-x Add Realm Names as labels instead of seed
	-x Shows play time on Load Game
- a log window in the game menu with the game log's old lines (game_log keeps none yet)

# Map
- markers on the minimap (npcs, quest givers, as above)
- a town marker at the minimap's edge with a town icon, hinting where to go (needs map markers, and edge markers
  for important ones)
- npc markers on the map, with their quest giver states
- Add markers on map uis
	- npcs
		- peaceful npcs
		- npcs with quests
		- hostile npcs
- Add ? and ! markers on the map
	- ? new quest
	- ! hand in quest
- Maps
	-x Move pieces pixel by pixel around player - set centre position of map
	- add a mask around map
	- update ony pieces and not entire map
	- zoom + - buttons on header
	- map texture can be seperate
		- optimized
		- spawn when map spawns
		- child of tunk
		- disable when ui closes / dies
		- updates when enabled / chunk changes
-x Move map UI as player moves
	- mask the map ui
	- or just disable when goes over edge for now
-x Make map move around player position
- Zoom in / out buttons / scroll wheel
- Keep track of chunks player has explored - fog of war
- Show percentage explored of Region - name the region
- When you open map, fade it in from player, one piece at a time
- show name label over town on map
- Blend in heights with voxel colors to give more of a mappy feel
- Add a compass symbol to show north etc

# Rendering, Lights and Cameras
- clouds can be a bit dark
- dust particles in the air round the terrain (ergo proxy, dystopian vibes)
- Vulkan renderer (handover: [tech/vulkan.md](tech/vulkan.md)): every part of [plans/vulkan.md](plans/vulkan.md) in; on a real android phone: rotation, restore
  and particle size (largePoints) untried
- make the walking camera animation feel more natural
    - just animate the head better and body
    - add tremble in the gait
    - think resident evil
- add trail particles like unity engine
- add Rainy Weather
	- rain particles from sky (transparent cubes instanced)
	- when they hit terrain, they melt, flatten animation (y scale) or something better
	- play generated rain drop souds in 3D - has to feel like rain
	- gray clouds, and many more clouds
- Cloud Voxes to spawn and draft through sky
	- transparent material
- Day and night cycle
    - dark at night
    - X minutes for day and night
    - hostile undead npcs spawn at night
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
-x Gpu meshing (doc/plans/gpu_meshing.md): terrain meshes on the gpu, vulkan's default (2026-11-20)
	-x opengl: off by default, it's slower there (perf_terrain far 32: idle -10% fps, far 8 streaming -16% fps,
	  doc/engine/metrics.md); its draw is every chunk's indirect draw from the main thread: fewer triangles (merging
	  faces), or one multi draw indirect per terrain, then default it on (--gpu_meshing to try it)
	-x after: a lost gpu context (android gl) remakes gpu meshes, water on the gpu, vox models and skeletons
- Lights: Add smooth lights for terrain faces, so the corners are darkened
- Smooth Lighting for terrain lights - smoothed edges
- Add slight directional light over the AO on colored voxes
- import texture outlines as a seperate mask texture
	- making it easier to change outlines
	- bitmask - 0 / 1 ?
- Use a MaskTexture in the generation data, use this to apply different materials on frames (mask just black and white array)
- Seperate character depth from block depth in settings
- PostProcessing: Add a Post Processor Noise option - Slider - we can reduce it or turn off
- PostProcessing: Add a Post Processor Vignette option - Slider - we can reduce it or turn off
- Fix the fog, make look nicer
- Rendering: Make it easier to add a custom material / shader
	- dynamically gets/adds components per shader file?

# Gizmos, Debug and Tools
- [x] Draw Terrain, Character, and Vode Gizmos with child bounds debuggers that follow their targets and clean up when disabled.
- A gizmo button in the "gizmos" ui for skeletons:
   - toggle skeleton bones visuals
   - toggle their transparency
   - toggle a face view, to debug the meshes
- add a mode where it shows block ids in item tooltips
- Draw X inside chunk after it builds sides - to debug this
- Tool: Make a region debugger, show the region bounds with a cross through each corner (X) A big X
- Debug Town Gizmo
- Debug House Gizmo
- Player Respawn Point Gizmos
- Render Lines at chunk when action happens
	- using an entity called ChunkBeamDebugger
	- One when it updates the Voxels
	- One when it updates the Lighting
	- One when it updates the Render Depth
- tools (this will help fix bugs)
	- press 'f' while raycasting chunk to select it as debug target
	- this will show the 'chunk ui' which shows all chunk info
- Chunk visualization debugger in gizmos (replacing the removed dead `ChunkDebugger` path):
	- show selected chunk bounds and position plus NodeDepth, RenderDepth, ActiveDepth and generation/LOD/light/mesh state
	- visualize six neighbour links and border faces, with colours for missing, extra/internal and mixed-LOD faces
	- reuse editor selection and gizmo drawing, keep the overlay debug-only and cheap when disabled, and add a screenshot fixture
- F6 key to toggle bone render debugs
- Make a easy way to add hotkey functionality
	- zox_on_key_pressed(key_z, test_thingo);
- Add a delete all savegames to the test window
- Click SoundData to play the sound
- Profiler should show exact frames
	- a second graph over top can show max system times
- Show max system time's graph, in red, overlay over the regular graph
- Make lines in plotgraph use a set value of the graph
	- set the graph based on max value in that frame, but use multiple curves
	- display frame time behind, and system time in front
- Add Terrain Depth to options - debug options

# Editor
- Inspector groups: labelled sections (name, parent, children, components, tags, pairs), children foldable;
  later group components by their module
- File window grid view: folders and files as icon tiles in a grid (like most file viewers), a toggle with the list
  view it has now
- Editor play controls (doc/plans/editor.md): a play / pause toggle and a stop button
- Editor docks: stacking several windows on one side (split it), then an editor option for what a drop on a
  taken side does: swap (the default now) or stack
- editor uis need close buttons
- Add a Toggle when entity has children in hierarchy, toggle will remove/add their children uis
- Arrows to fold/unfold children in hierarchy
- Add mask on ScrollArea, so it hides off buttons when they overflow
- Indent the buttons instead of adding "-" to them
- For Edit mode - remove main menu
	- add canvas lines to show
- Dock window - inspector on right, hierarchy on left of canvas
- Set editor text contrast alot higher, black and white
- Click TextureData label to open a texture window
- Click MeshIndicies or MeshVertices label to open a Mesh Window
- Shrink Game Viewport and put Editor Buttons as icon buttons around side, like gizmos - docked
- Add Statistics Overlay
	- Show counts for many things

# Inputs
- We need a target window for player, whichis the last selected one
- Button Mapping
	- Add Button Mapping Module
	- so the player systems use those instead
- Gamepads
	- Tooltip should just be at top right of screen when finger is off ui
	- add controller vibration support
	- Add haptic feedback rumble when hit
	- Add GameMenu RB and LB to switch between UIs
	- Navigation on UIs should also auto scroll down on the options menu
- Touchscreen
	- Add auto jump option - for touchscreen + option to disable
	- make jump button use - ClickingEvent instead of ClickEvent
		- so we can hold jump button
		- Make button activate while holding - on clicked rather than first click
- consider prompts for inputs when character is less than a day old
    - when new character, show prompts for things, based on device
    - this will help new players get used to the buttons
    - e.g. X to Talk at bottom right
- Add option tab: key bindings, so we can bind each key to a new input slot
    - requires input slots feature

# Saves, Realms and Game States
- export / import button for game data (saves, settings), on android too: a new signing key or a reinstall wipes the
  app's data, so players need a way to keep their saves
- save data for characters: only what changed from their base, low cost on disk, a stress test
- Add realm names
    - need ui input field / TextInputs
    - block should block at position of new character
- load names instead of ids in the load realm ui
- sort load realm ui by latest played
- add a cconfirm screen when deleting realm
- characters need io: dirty flagging, performant (thousands of npcs later), everything users can edit (items,
  levels), future proof; a complex problem, a doc/plans doc first
- Save and load the player: its items (inventory, gear, actionbar), stats (levels, health, experience), skills,
  quests and body parts, with the realm, so a continued game has what it had
	- by entity, not ids: save what each item or stat is (its realm item's name or seed), relink on load
	- tst: play, change items and stats, save, continue, everything matches
- save player character slot data
	- items, skills, etc whatever is there
- load player character slot data
- SaveLoad Items - using new Saves Module for better workflow
- Save/Load Realm Blocks + data to future proof updates
- realm clock, later: animations, the world (sky, doors), timers and particles onto the realm's time (doc/plans/realm_clock.md)

# Local Coop
- use second camera only in game for second player / inputs too or whatever

# Networking
Rooms on the lan, how they work: [engine/networking.md](engine/networking.md), done so far: [plans/networking.md](plans/networking.md).
In order, towards playing a whole game together. Each in the net/ sub module of the module that owns it, with a
two process test (network_pair) where it crosses machines.
- Load the host's chunks: a client asks for the chunks the host has edited or saved (Edited, its chunk files), the host
  sends their octrees (and block datas, actives) in pieces, reliably; the client uses them instead of generating
	- a saved realm hosted later: its edits from before are in its files, not the room's edit log (chunks3/net)
	- the block table's hash in the welcome: a client with other blocks (or other block indexes) doesn't join
- Block activations on a queue (doors, gravity cubes, refactors.md), then shared as edits are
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

- [ ] Finish the terminal HUD. Add a vertical scroll area and scrollbar for terminal logs. Wrap long output within the log viewport.
- [x] Add an args ECS submodule in `src/_/args`, imported by `src/_/core.c`. Put arg definitions, lookup and dispatch there. HUD input and output belong in HUDs.
- [x] Link the terminal to the app with an exclusive `ArgManagerLink`. Parent named `Arg` entities to that manager. Resolve slash commands and build `/help` from its arg children.
- [x] Migrate legacy entity-reference links used by args, starting with `SettingLink`, to zox relationships. Update Options controls, XR callers and tests together.
- [x] Dispatch submissions through ECS events. Keep argument text and the reply destination specific to each invocation. Allow other modules to handle their own arg tags, including future in-game test commands.
- [x] Add one generic settings observer for args tagged `SetSetting`. Follow the arg's `SettingLink`, validate against the setting's type and bounds, and use the existing apply and save path. Wire up `/set fog 0.3` first.
- [ ] After the keyboard input refactor, extend the terminal regression to drive the physical key binding and verify gameplay input capture and lookup across realm changes. `terminal_args` covers app ownership, help, reply isolation, scrollback, Fog validation, rendering and persistence. `options_tabs` covers the migrated Options link.
- [x] Share numeric parsing and bounds between `--fog` and `/set fog`, preserving startup precedence and early initialization order.

# Devops
- Github actions: more targets in .github/workflows/build.yml (see doc/engine/devops.md)
	- web
	- a versioned release when a v* tag is pushed
- Codeberg: all the builds there (.forgejo/workflows/build.yml builds linux x64 vulkan and windows, copies the rest
  from github), see doc/engine/devops.md Todo

# Platforms
- Make Glut Build work
	- Glut should spawn a window
	- We should wrap all other sdl functions properly for glut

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
- Punch in VR as a motion (inspired by Sword Art Online): the player's hands always drive the body's arms (xr/fun/hands.c,
	the body has to match the real hands or it disorientates), the punch skill only shows the movement (a ghost of the
	arm's ik path, bones/ik/sys/swing.c, dat/swings.c) and scores the real hand's path against it over its swing time: a close match
	does extra damage

# Tests
- Core allocated-component stress: extend arrayd_moves and queue_moves with more component combinations, payload sizes
  and table shapes, measuring Flecs' retained tables separately from leaked payloads. Keep allocation regression tests
  in core rather than spawning high module game objects to measure them
- Character lifecycle integration: spawn a small number of characters, wait for BodyDirty end and their active skeleton
  meshes ready, delete them and check descendants and gpu objects are cleaned up. No heap threshold: the core move tests
  own allocation regressions, this one owns the character hierarchy's lifecycle
- XR (doc/plans/xr.md): rays from the hands at 3D ui, every menu as a 3D list, the player; build src/xr for Android (untouched by a compiler since the cleanup, no NDK on the
	board); on a headset: the projection's flipped y with glFrontFace(GL_CW), and the mixed pose handed to OpenXR
- add a test for streaming between chunks, this can be reused to test its speed for optmization too
- Test WaveFunctionCollapse
- Spawn NPC - Humanoid -Test
- Write a test function to spawn a world item to pickup
- write pickedup item test
- Test Dialogue function
	- animate scale for each new character 0->1.2->1 (3 frames)
	- remove the glitchy first letter - probably due to it spawning
- go overe uis and add more tests in that module
    - when you add in tabs
    - keep tabs simple but reuseable
- for our model test - change mesh every 5 seconds to a variant model
	- showcase variants
- test for spawning all models under realm
- Simple test function to spawn vox mesh
	- just the mesh itself, usign a entity reference
- New Test: Spawns MeshViewer ui based on inside chunk data
- write up some editor module tests too
    - making sure the data is all updating properly to the ui
- A stress test with 100k terrain chunks, to try fewer states: a byte component (even one generate state in core)
  instead of event tags added and removed. The tags fragment tables (each new table runs ~380 observers, 20k to 40k
  moves a flight) but they let systems skip idle chunks entirely; a byte means every system checks 100k idle
  chunks every frame, so idle frame time may go up. Measure both at the high end (idle frame time with 100k chunks
  loaded, and flying) before changing anything (the user, 2026-11-15; numbers so far in refactors.md, Optimizations)
- add a table test, for when in game, check total flecs tables, this needs to be reduced to reduce our query times - can add this to tst module in src, it sits on top of engine
- Test Pipeline sync points before i finish
- write a test for binary size
    - are tests shipped with release?
    - done: tst binary_size logs the size, budget via zox_tst_binary_mb (log only until a number is picked)
    - needs: a budget number from the user; check the release build (bsh/build.sh, no --debug) for test code in it
    - try to reduce, propose if any bigger changes first
- Add node and model tests
- --nohud for screenshot tests (hide the hud), and a clear sky view (lift the player, its body hidden: the camera in
  its head sees its hat looking up), then add tst sky_clouds (written, not added)
- lights settle: after a block changes, light propagation finishes within a few frames
- tst model_variants: one model from 16 realm seeds, screenshotted in a 4x4 grid of viewports, so similar objects
  can be made to vary more (every realm should feel unique)
	- like tst model_views (src/models/tst/model_views.c): realms generated one after another, a copy of the model's
	  mesh from each, a camera per cell filtered to its copy (CameraFilter, CameraRenderer), gray, --1080p
	- checks every cell drew, logs a variety score (pairs of cells that look different), fails if most look the same
	- bash bsh/variants.sh <name> -> tst/variants/<name>.png, like bsh/model.sh
- write a grid spawn test for every model
- write a grid spawn test for every character
- Add test function for spawning a Terrain Chunk
- Animate Text test
- add a section on readme.md with some razzle dazzle stats from tests
	- add a test that might be impressive and measure engine capacity for this
- write bsh/test.sh that takes in test name
	- it will find the test in the modules tst folders
	- it will compile that file with zoxels src and flecs
	- it outputs a test to run
- Add 2D rendering testss

# New
- Part of the [todo](todo.md), done items go in [done.md](done.md)
- New modules and features

# Quadpeds
- add a second skeleton type, thats a four walker, and a wolf npc, so itd need new body parts etc
	- this is an expansion of current body parts and animations
	- we will need a head generated differently to current humanoid ones
	- we should polish the blueprint system too that body parts use
	- it also needs a tail, later we can add more bones per part, but for now itll still use the same simple methods

# Turrets
- Turrets are items
- Can place like a minivox
- They have seperate parts, so different entity
	- base vox model
	- cannon model
- aim cannon at targets
- instanced rendering
- uses projectiles to hit nearby targets

# Crafting
- Fix Crafting and use Slots for them
- Output Craft Slot, pickup only
- Pickup item to change after any of the other slots change, using recipe data to match

# Pets
- Spawn mr penguin on screen
- Give the ability to change his hat
- Make a penguin module
- Adds a penguin to taskbar
- Adds a penguin render scene and 3 buttons to change his hat
- Spawn label top left above stats - show block / npc selected
- Generate a mouse texture - arrow
- Maximize a window - button on map header
- Resize window grabber at corner

# Genetics
- Add dna, array of bytes, per npc
- only for unique npcs
- dna linked in their body parts too
- its used as a seed, so all parts use it
- population is at a region level, it has data for the entire coutn
- npcs can breed and cross dna for their kids

# Affection
- npcs can have affection or hostility for others
- this can effect clan alignment
- it will also increase chance for breeding

# Towns
- villager tags for npcs in towns
- they can have roles, like mayor, 'jobs' module

# Doors
-x add door model, two blocks tall
-x when right click, swing open
- door open close sound
- save load open state

# Settings

# Low Priority
- Player Respawn Point Gizmos
- Stream Level - Region only for initial game town spawning!
- Tunk LOD Levels
	- So we dont generate maps for far away chunks
- Update frame texture outline when icon is selected!
- Save/Load Realm Blocks + data to future proof updates
- NPC RaycastRange add ActiveAction to NPCs - active_action_range_system
- Add Tooltips to Empty Slot Frames
- Selected Text option - update the Glyph Colors
- Debug Town Gizmo
- Debug House Gizmo
- Make Glut Build work
	- Glut should spawn a window
	- We should wrap all other sdl functions properly for glut
- tools (this will help fix bugs)
  - press 'f' while raycasting chunk to select it as debug target
    - this will show the 'chunk ui' which shows all chunk info
    - itll have a close button on it
    - Stats
      - Verts
      - States?
      - Idk

## Rendering
-x push voxel data and generate mesh on gpu

# Whimsy
-x everyone needs more
- An npc should shift resolutions, when they have a debuff called unknown
- An npc thats from the void dimension
	- when its dying, its death animation is lowering its resolution
- Add npc that dies when you talk to it
	- death node in dialogue
- Add cracked bricks, a weaker version of bricks, 1 / 8 chance to spawn on wall
- Why cant i touch and drag two windows at once???
	- with multiple fingers
- Make a mushroom we can throw on ground
	- does disease damage once it hits an npc
- Create jingle, a bunch of sounds that play in sequence, can be spawned from events like sounds, when a new ui opens etc
- Stress test mode - add a multiplying slime that dies fast

# Future
- Bigger ideas for later
### Alien Languages
- npcs speak their own languages, not english, for the alien world feeling (like hyperlight drifter)
	- the dialogue box is a translator, what they say is translated, not spoken
	- major cities speak a common tongue, the wilds their own languages
- each language its own sounds: a set of phonemes, syllable shapes and rhythm
	- voices already babble syllables (sounds/bop/voice.c, dialogues/fun/voice.c)
	- a language could pick which consonants and vowels it uses, and how syllables are built (cv, cvc, ccv)
	- the babble would follow the language, not the english letters
- the translator could be imperfect: untranslated words shown in glyphs, learning a language translates more

### Multi Chunk Models
- if models grow past what a frame can mesh (a depth 5 mesh is ~5ms): models split into chunks, like Teardown
	- cap a model chunk at depth 4 (16^3), bigger models are several chunks
	- each chunk meshes on its own, so the mesh budget splits a model across frames
	- an edit only rebuilds its chunk, how chunked voxel engines keep rebuilds small
	- bones / skeleton meshes per chunk, lods per chunk

# Zixel
- Add tilemap
	- create mesh based on solids
	- apply textures
- generate mesh using smooth terrain
	- 2D marching cubes
- paint in grass over soils
- Add simple main menu - just play and exit
- Make start cube only for zoxel
	- add to boot event
- Tilemap
	- chunks2
-x Package /gam/zixel/res too
-x when testing - test with local resources too
