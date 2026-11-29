// a damaged block's health: an entity (WorldBlock) under its chunk, linked from its voxel
//  - its health and health regen: the realm's stats (instances, as a character's), its children; the regen fills it
//      (stat_regen_system), once full again it's removed (block_health_event)
//  - its cracks: a vox of its block's own model (prefab_block_crack, a block vox's clone) drawn in the voxel's place
//      (VoxelDrawn: the chunk's meshes leave it out, chunks3 fun/drawn.c), cracking a frame at a time as its health
//      picks (models: vox_crack_system); healed, the chunk draws it again; broken, the vox plays on to black and pops
//  - or, the low option (block_vox_cracks off, the Vox Cracks setting): a see through textured cube over it
//      (prefab_block_crack_textured, textures: crack_texture_system), the chunk drawing the block under it

// its cracks' frame for a health: more damage, a later frame, the last (black) only as it breaks
static inline byte block_crack_frame_at(float value, float max) {
    if (max <= 0 || block_crack_frames == 0) {
        return 0;
    }
    const int frame = (int) ((1 - value / max) * (block_crack_frames - 1));
    return (byte) int_clamp(frame, 0, block_crack_frames - 2);
}

static inline entity block_health_stat(ecs* world, entity block) {
    return zox_get_child_by_id(world, block, zox_id(StatState));
}

// its cracks: a crack vox or textured cracks (both hold VoxCracks)
static inline entity block_health_crack(ecs* world, entity block) {
    return zox_get_child_by_id(world, block, zox_id(VoxCracks));
}

// its cracks' frame to head for (a crack vox's or textured cracks')
static inline void block_crack_target(ecs* world, entity crack, byte frame) {
    if (zox_has(crack, CrackTexture)) {
        zox_setv(crack, TextureFrameTarget, frame);
    } else if (zox_has(crack, ModelFrameTarget)) {
        zox_setv(crack, ModelFrameTarget, frame);
    }
}

// a hit's place in a block, 0 to 1 each axis: from where it hit, the block's centre and size
static inline float3 block_crack_local(float3 hit, float3 center, float scale) {
    return (float3) { (hit.x - center.x) / scale + 0.5f, (hit.y - center.y) / scale + 0.5f, (hit.z - center.z) / scale + 0.5f };
}

// a hit's cracks on a block's cracks, starting on the frame they show; 0 if one's near it
byte block_crack_hit(ecs* world, entity crack, float3 local, float3 normal) {
    if (!zox_valid(crack)) {
        return 0;
    }
    if (zox_has(crack, CrackTexture)) {
        // its cracks on its faces' texture: frames from the one shown on drawn again
        const int length = zox_crack_side_size;
        const byte shown = zox_getv(crack, TextureFrame);
        zox_muter(crack, VoxCracks, cracks);
        if (cracks->length != length * length * length || !vox_crack_add(cracks->value, length, local, normal, shown,
            zox_getv(crack, Count), (uint) zox_getv(crack, Seed))) {
            return 0;
        }
        const int2 size = zox_getv(crack, TextureSize);
        zox_muter(crack, TextureFrames, frames);
        if (frames->length > shown * size.x * size.y) {
            resize_TextureFrames(frames, shown * size.x * size.y);
        }
        return 1;
    }
    const byte shown = zox_getv(crack, ModelFrame);
    const byte frames = zox_getv(crack, Count);
    const entity source = zox_get_link(world, crack, CloneVoxLink);
    const int length = zox_valid(source) ? octree_size(zox_getv(source, NodeDepth)) : 0;
    zox_muter(crack, VoxCracks, cracks);
    if (!length || cracks->length != length * length * length) {
        return 0;
    }
    if (!vox_crack_add(cracks->value, length, local, normal, shown == 255 ? 0 : shown, frames,
        (uint) zox_getv(crack, Seed))) {
        return 0;
    }
    zox_add(crack, VoxCracksDirty);
    return 1;
}

// a block's cracks as voxels: its first hit's, and the small ones opening as its health drops
static inline void block_cracks_new(VoxCracks* cracks, int length, float3 local, float3 normal, uint seed) {
    resize_VoxCracks(cracks, length * length * length);
    if (!cracks->value) {
        return;
    }
    memset(cracks->value, 255, cracks->length);
    vox_crack_add(cracks->value, length, local, normal, 0, block_crack_frames, seed);
    vox_crack_spread(cracks->value, length, block_crack_frames, seed);
}

// a block's cracks: a vox of its model in its voxel's place, its first hit's cracks, its frame from its health
entity spawn_block_crack(ecs* world, entity block, entity meta, byte block_index, byte3 position, float3 center,
    float block_scale, float3 local, float3 normal, byte frame)
{
    const entity model = zox_get_link(world, meta, ModelLink);
    if (!zox_valid(model) || !zox_has(model, VoxelNode) || !zox_has(model, NodeDepth)) {
        return 0;   // no model of its own (water, a textured block): the chunk keeps drawing it
    }
    const byte depth = zox_getv(model, NodeDepth);
    // its voxels the block's size over its model's (the model has no scale of its own)
    const float voxel_scale = block_scale / octree_size(depth);
    const entity e = spawn_block_vox(world, prefab_block_crack, meta, model, block_index, depth, 0, position, center,
        voxel_scale);
    zox_set_parent(world, e, block);
    const uint seed = get_int3_hash(byte3_to_int3(position)) ^ (uint) (center.x * 7 + center.z * 13);
    zox_setv(e, Seed, seed);
    zox_setv(e, ModelFrameTarget, frame);
    zox_setv(e, BlockCrumble, zox_has(meta, BlockCrumble) ? zox_getv(meta, BlockCrumble) : 0);
    VoxCracks cracks = { 0 };
    block_cracks_new(&cracks, octree_size(depth), local, normal, seed);
    zox_set_ptr(e, VoxCracks, cracks);
    dispose_VoxCracks(&cracks);
    return e;
}

// a block's textured cracks (the low option): a see through cube over it, the same cracks as a crack vox's on its 6
//  faces (they wrap round its edges), its frame from its health
entity spawn_block_crack_textured(ecs* world, entity block, byte3 position, float3 center, float block_scale,
    float3 local, float3 normal, byte frame)
{
    const entity e = spawn_cube_textured_with_shader(world, prefab_block_crack_textured, 0, center, block_scale,
        shader_textured3_overlay);
    zox_set_parent(world, e, block);
    const uint seed = get_int3_hash(byte3_to_int3(position)) ^ (uint) (center.x * 7 + center.z * 13);
    zox_setv(e, Seed, seed);
    VoxCracks cracks = { 0 };
    block_cracks_new(&cracks, zox_crack_side_size, local, normal, seed);
    zox_set_ptr(e, VoxCracks, cracks);
    dispose_VoxCracks(&cracks);
    zox_setv(e, TextureFrameTarget, frame);
    return e;
}

// a damaged block's health: its health and its regen the realm's (a stat state without one), its cracks drawing it
entity spawn_block_health(ecs* world, entity chunk, entity meta, byte block_index, byte3 position, float health,
    float max, float3 center, float block_scale, float3 local, float3 normal)
{
    const entity e = zox_ins(world, prefab_block_health);
    zox_setv(e, VoxelLocalPosition, position);
    // under the chunk (not fragmenting, like its block voxes): ending the game deletes the chunk and takes the health
    //  and its children with it (tst end_game_cleanup)
    zox_set_parent_non_fragment(world, e, chunk);
    const entity terrain = zox_get_parent(world, chunk);
    const entity realm = zox_valid(terrain) ? zox_get_link(world, terrain, RealmLink) : 0;
    const entity realm_health = get_realm_stat_by_id(world, realm, zox_id(StatHealth));
    spawn_stat_state(world, e, realm_health ? realm_health : prefab_stat_state, health, max);
    const entity realm_regen = get_realm_regen_of(world, realm, realm_health);
    if (realm_regen) {
        // linked to its own health by stat_regen_system (the realm regen's link resolved to it)
        spawn_stat_regen(world, e, realm_regen, block_health_regen);
    }
    const byte frame = block_crack_frame_at(health, max);
    if (!block_vox_cracks) {
        // the low option: over the block, the chunk keeps drawing it
        spawn_block_crack_textured(world, e, position, center, block_scale, local, normal, frame);
        return e;
    }
    const entity crack = spawn_block_crack(world, e, meta, block_index, position, center, block_scale, local, normal,
        frame);
    if (crack) {
        // lit as the terrain lights its block's faces (colored3D_faces), relit as its chunk's lights change
        //  (relight_block_voxes); it draws the voxel once it's meshed and showing (block_crack_shown_system)
        zox_link(world, crack, MaterialLink, material_colored3D_faces);
        const FaceLights lights = block_crack_face_lights(world, chunk, position, center, block_scale);
        zox_set_data(crack, FaceLights, lights);
    }
    return e;
}

// a block broke: its cracks let go of it, played on to black and popped (vox_crack_system), they mesh where it was;
//  textured cracks played to black, then faded
static inline void block_crack_break(ecs* world, entity block) {
    const entity crack = block_health_crack(world, block);
    if (!zox_valid(crack)) {
        return;
    }
    zox_set_parent(world, crack, 0);
    if (zox_has(crack, CrackTexture)) {
        // its frames to its last (black), then it fades
        const byte last = block_crack_frames - 1;
        const double black = (last - zox_getv(crack, TextureFrame)) / (double) block_crack_frame_rate;
        zox_setv(crack, TextureFrameTarget, last);
        zox_set(crack, AnimationStart, { zox_current_time + black });
        zox_set(crack, FadeOutTime, { 0.6f });
        zox_set(crack, DestroyInTime, { black + 0.6 });
        return;
    }
    zox_setv(crack, ModelFrameTarget, block_crack_frames + zox_vox_crack_pop - 1);
    // gone if it never pops (its model went)
    zox_set(crack, DestroyInTime, { 4 });
}

// a block healed to full: its health (and its cracks with it) let go, its voxel unlinked
void remove_block_health(ecs* world, entity block) {
    const entity chunk = zox_get_parent(world, block);
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode)) {
        zox_delete(block);
        return;
    }
    const byte depth = zox_getv(chunk, NodeDepth);
    const byte3 position = zox_getv(block, VoxelLocalPosition);
    // its crack vox stays under the chunk till the chunk draws the block again (block_crack_handoff_system)
    const entity crack = block_health_crack(world, block);
    if (zox_has(block, VoxelDrawn) && zox_valid(crack) && zox_has(crack, VoxCracks)) {
        zox_set_parent(world, crack, chunk);
        zox_set(crack, Busy, { 1 });
        zox_set(crack, DestroyInTime, { 3 });   // if the chunk never meshes (it's gone)
    }
    spinlock* write_lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(write_lock);
    VoxelNode* root = zox_get_mut(chunk, VoxelNode);
    VoxelNode* leaf = root ? open_VoxelNode(root, depth, position) : NULL;
    if (leaf && get_node_entity_VoxelNode(leaf) == block) {
        destroy_node_link_VoxelNode(world, leaf);
    } else {
        zox_delete(block);
    }
    zox_octree_lock_end(write_lock);
    // the chunk draws it again as it goes (VoxelDrawn's cleanup, chunks3 voxel_drawn_removed)
}
