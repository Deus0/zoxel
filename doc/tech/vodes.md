# Vodes

Voxel entities: entities that stand in for, or sit in, a chunk's voxels. Block voxes (grass, beds, doors, chests),
a hit block's health and its cracks.

- Module: [src/vodes](../../src/vodes): [vodes3](../../src/vodes/vodes3) (block voxes, block health, cracks),
  [doors](../../src/vodes/doors), [beds](../../src/vodes/beds), [activations](../../src/vodes/activations) (using a
  block), its settings in [set/_.c](../../src/vodes/set/_.c)
- Where a placed block's data lives (its voxel, `BlockDatas`, its entity): [blocks.md](blocks.md)
- The cracks' data and textures: [textures/gen/crack.c](../../src/textures/gen/crack.c); a crack vox's frames:
  [models/fun/crack.c](../../src/models/fun/crack.c)

## Block voxes

A block with a model of its own (grass, a bed, a door) is drawn by an entity, not its chunk's mesh: its block's
`BlockModel` isn't a cube, its `BlockMaterial` none, so the chunk meshes no faces for it.

- Spawned by `vodes_spawn_system` while a game plays, for a chunk at full detail: `spawned_block_vox` makes one from
  its block's `BlockPrefabLink`, a clone of its model (`spawn_block_vox`: `CloneVox`, `CloneVoxLink`, the clone in
  `clone_vox_system`) or an instance (`spawn_block_vox_instanced`, `RendererInstance`)
- Linked from its voxel's node (`link_node_VoxelNode`, the node's entity), a child of its chunk (non fragmenting),
  its place in it `VoxelLocalPosition`
- Lit like the terrain round it: `Brightness` (the sky's light) and `BlockBrightness` (blocks'), the brightest of
  its own voxel and its 6 sides (`set_block_vox_brightness`), again when its chunk's lights change
  (`block_vox_lights_system`, `relight_block_voxes`, its neighbours' too)
- Gone once its chunk drops below full detail (`vodes_despawn_system`), or its voxel turns to air
  (`vodes_remove_system`); nothing on it is saved
- The test level has none (`zox_tst_level_vodes`), the debug setting No Vodes turns them off

## A hit block's health

A block has no health until it's hit. `damage_terrain_block` (skills) queues a `BlockDamageUpdate` on its chunk
(`BlockDamageQueue`): its voxel, the damage, where it hit and that face's normal (the cracks start there).
`block_damage_queue_system` takes them:

- First hit: a health entity (`prefab_block_health`, `WorldBlock`) under the chunk at `VoxelLocalPosition`, linked from
  its voxel. Its health and health regen are the realm's stats, instances of the realm's health and of the regen
  linked to it, made as a character's ([stats.md](stats.md), `spawn_block_health`). Its health starts in its block's
  `BlockHealth` range.
- Its regen fills it (`stat_regen_system`, like anyone's): `block_health_regen` is only its regen stat's starting
  value, nothing reads the global after.
- Its health stat's `Dirty` (a hit, or a whole point healed) runs `block_health_event`: its cracks head for the frame
  its health picks (`block_crack_frame_at`), and once full it's removed (`remove_block_health`: its voxel unlinked,
  its stats and cracks with it).
- Health at 0: its voxel set to air (`VoxelNodeQueue`), its cracks let go to play on and pop (`block_crack_break`).
- A block vox (grass) keeps its health on itself (`StatValue`), no stats, no cracks.
- `BlockInvinsible` blocks take none (a hard sound).

## Cracks

A hit block's cracks are a grid of its voxels (`VoxCracks`, textures), each the frame it cracks on (255 never),
`(x * length + y) * length + z`. Every frame is in it at once: a voxel shows cracked on a frame at or after its own.

- A hit (`vox_crack_add`) walks over the cube's surface from where it landed, 3 to 5 walks, branching, wrapping round
  its edges and corners onto the next face (`vox_crack_walk`); a walk's voxels crack later the further along, a few a
  frame. One near a crack already showing starts none.
- As its health drops, small cracks open over it, a few each frame, anywhere (`vox_crack_spread`).
- They widen a voxel a frame round their lines (`vox_crack_widen`, worked out when a frame's drawn): only lines on
  the first frame, the whole block black on its last.
- Its last frame (`block_crack_frames` - 1) is only reached as it breaks: alive it heads for at most the one before.
- A new hit changes only frames from the one showing on.

Drawn one of two ways, the Vox Cracks video setting (`block_vox_cracks`), kept by a crack made under it:

| | crack vox (on, the default) | textured cracks (off, the low option) |
|---|---|---|
| what | a vox of its block's own model (`prefab_block_crack`, from `prefab_vox`, a clone via `spawn_block_vox`) in its voxel's place | a see through cube over it (`prefab_block_crack_textured`), its 6 faces tiles of one texture (`cube2_uvs_sides`) |
| a frame | its model's voxels, cracked ones the crack colour, some of its crack lines' voxels gone by its block's `BlockCrumble` (sand most), remeshed (`vox_crack_system`, models) | each pixel the surface voxel under it, black once cracked, clear before (`generate_texture_crack`, `crack_texture_system`) |
| the chunk | leaves the voxel out while it's drawn (below) | draws the block under it |
| broken | plays on to black, then pops: more of it gone each frame (`zox_vox_crack_pop`), then deleted | plays to black, then fades (`FadeOutTime`) |
| drawn by | `vox_render_system`, lit by face (below) | `textured_transparent_render_system`, `textured3_overlay.frag`, after the terrain, blended |

Its shown frame steps a frame at a time towards its target (`ModelFrame` / `ModelFrameTarget`, or `TextureFrame` /
`TextureFrameTarget`), `block_crack_frame_rate` a second, back too as it heals.

## A voxel drawn by an entity (VoxelDrawn)

The crack vox replaces its block's look without changing the grid: the chunk keeps the voxel (collisions, light and
saves don't change) and only stops drawing it.

- A chunk's child with `VoxelDrawn` and `VoxelLocalPosition`: both meshers' grids read its voxel as air at full
  detail (`voxel_grid_hide_drawn`, chunks3 [fun/drawn.c](../../src/chunks/chunks3/fun/drawn.c): `chunk_voxel_grid`
  for cpu meshes and smooth lights, `chunk_gpu_grid_fill` for gpu), so its own faces go and its neighbours' faces
  into it show (a crumbled vox has holes). The chunk has `VoxelsDrawn` while it has any (only those are looked
  through). Coarser lods draw the block as always.
- Handed over without a gap each way ([sys/block_crack.c](../../src/vodes/vodes3/sys/block_crack.c)):
  - hit: the chunk leaves the voxel out only once the crack vox is meshed and showing (`block_crack_shown_system`
    adds `VoxelDrawn`)
  - healed: the crack vox stays under the chunk (`Busy` 1, then 2) till the chunk has meshed the block again, then
    goes (`block_crack_handoff_system`); `chunk_meshes_loading` counts a gpu mesh's count still coming back
    (`MeshFence`)
  - while both draw it a frame or two, the crack vox is a hair bigger (`Scale1` 1.004): no z fighting
- However `VoxelDrawn` goes (healed, despawned, deleted with its chunk), the chunk meshes it again: an observer on
  its removal (`voxel_drawn_removed`, chunks3), so no path that deletes it has to know.

## Lighting a crack vox

A crack vox is lit as the terrain lights its block's faces, so it doesn't show by a lamp or at night.

- It draws with `material_colored3D_faces` (its `MaterialLink`, rendering3
  [mat/colored_faces.c](../../src/rendering/rendering3/mat/colored_faces.c)): each face blends its 4 corner lights,
  the sky's and blocks' (`colored3D_faces.frag`); its face from the screen's derivatives, its place on it from the
  block's centre and size.
- Its `FaceLights`: each face's corners from `smooth_face_lights` (the terrain's smooth lights,
  lights3 build_smooth.c), set as it spawns (`block_crack_face_lights`) and again when its chunk's lights change
  (`relight_block_voxes`).
- Vox ambient occlusion only darkens (chunks3 dat/_.c): an open face is its palette's colour, as its block's texture
  bakes it, so a vox of a block matches it.

## Settings

[src/vodes/set/_.c](../../src/vodes/set/_.c):

| value | what |
|---|---|
| `block_crack_frames` | its cracks' stages, 10: its health picks one, the last black as it breaks |
| `block_crack_frame_rate` | frames a second its cracks grow or heal by |
| `block_health_regen` | its health regen stat's starting value (health a second times `regen_rate`) |
| `block_vox_cracks` | the Vox Cracks setting (video): a crack vox, or textured cracks |

Per block kind, on its meta: `BlockHealth` (its health's range), `BlockCrumble` (0 to 255, how much of its crack
lines fall away: set in gam/zoxel/sys/biome_blocks.c), `BlockInvinsible`.

## Tests

| test | checks |
|---|---|
| `block_health` | its stats the realm's, its regen linked, it heals and goes, the chunk's grid and mesh while cracked and healed, no frame without the block drawn |
| `block_crack_textured` | the same with textured cracks: the chunk drawing the block all along |
| `block_crack_light` | beside a glow stone, a crack vox as bright as its block was |
| `coop_block_crack` | split screen, each player sees cracks on the block they hit (either kind) |
| `vox_crack` | walks wrap edges, frames only add, widening covers it by the last, crumble, popping (no world) |
| `texture_crack` | the textured faces: cracks bleed round edges, every pixel black on the last (no world) |
| `block_break` | breaking blocks across a chunk seam, the faces left |

## Things that caught us

- `DestroyInTime` 0 means none: it doesn't delete. `DestroyInFrame` deletes this frame.
- `RealmLink` is a link: `zox_has(e, RealmLink)` is false, read it with `zox_get_link`.
- `prefab_block_vox` has no gpu mesh components: a vox drawn on its own derives from `prefab_vox`.
- A realm block's model has no `BlockScale` (it's sized where it's drawn): a clone keeps its own then
  (`clone_vox_system`), so set it to the block's size over its voxels.
- A crack vox's `ModelFrame` 255 is nothing shown yet: its first frame shows its target at once.

## Planned

- Breaking off parts of a block vox (minivoxes) with the same frames, and parts of other models
- Per block kind regen (its meta, beside `BlockHealth`)
- Particles from a hit block in its voxels' colours (todo.md, Blocks)
