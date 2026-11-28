// a damaged block's health: an entity (WorldBlock) under its chunk, linked from its voxel
//  - its health and health regen: the realm's stats (instances, as a character's), its children; the regen fills it
//      (stat_regen_system), once full again it's removed (block_health_event)
//  - its cracks: a vox of its block's own model (prefab_block_crack, a block vox's clone) drawn in the voxel's place
//      (VoxelDrawn: the chunk's meshes leave it out, chunks3 fun/drawn.c), cracking a frame at a time as its health
//      picks (models: vox_crack_system); healed, the chunk draws it again; broken, the vox plays on to black and pops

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

static inline entity block_health_crack(ecs* world, entity block) {
    return zox_get_child_by_id(world, block, zox_id(VoxCracks));
}

// a hit's place in a block, 0 to 1 each axis: from where it hit, the block's centre and size
static inline float3 block_crack_local(float3 hit, float3 center, float scale) {
    return (float3) { (hit.x - center.x) / scale + 0.5f, (hit.y - center.y) / scale + 0.5f, (hit.z - center.z) / scale + 0.5f };
}

// a hit's cracks on a block's crack vox, starting on the frame it shows; 0 if one's near it
byte block_crack_hit(ecs* world, entity crack, float3 local, float3 normal) {
    if (!zox_valid(crack)) {
        return 0;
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
    const int length = octree_size(depth);
    VoxCracks cracks = { 0 };
    resize_VoxCracks(&cracks, length * length * length);
    if (cracks.value) {
        memset(cracks.value, 255, cracks.length);
        vox_crack_add(cracks.value, length, local, normal, 0, block_crack_frames, seed);
    }
    zox_set_ptr(e, VoxCracks, cracks);
    dispose_VoxCracks(&cracks);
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
    const entity crack = spawn_block_crack(world, e, meta, block_index, position, center, block_scale, local, normal,
        block_crack_frame_at(health, max));
    if (crack) {
        // its crack vox draws the voxel now: the chunk (and a neighbour it borders) meshes without it
        zox_add(e, VoxelDrawn);
        if (!zox_has(chunk, VoxelsDrawn)) {
            zox_add(chunk, VoxelsDrawn);
        }
        set_block_vox_brightness(world, chunk, position, crack);
        voxel_drawn_dirty(world, chunk, position);
    }
    return e;
}

// a block broke: its cracks let go of it, played on to black and popped (vox_crack_system), they mesh where it was
static inline void block_crack_break(ecs* world, entity block) {
    const entity crack = block_health_crack(world, block);
    if (!zox_valid(crack)) {
        return;
    }
    zox_set_parent(world, crack, 0);
    zox_setv(crack, ModelFrameTarget, block_crack_frames + zox_vox_crack_pop - 1);
    // gone if it never pops (its model went)
    zox_set(crack, DestroyInTime, { 4 });
}

// a block healed to full: its health (and its cracks with it) let go, its voxel unlinked, the chunk draws it again
void remove_block_health(ecs* world, entity block) {
    const entity chunk = zox_get_parent(world, block);
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode)) {
        zox_delete(block);
        return;
    }
    const byte depth = zox_getv(chunk, NodeDepth);
    const byte3 position = zox_getv(block, VoxelLocalPosition);
    const byte drawn = zox_has(block, VoxelDrawn);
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
    if (drawn) {
        voxel_drawn_dirty(world, chunk, position);
    }
}
