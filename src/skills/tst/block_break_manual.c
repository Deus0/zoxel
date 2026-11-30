// Manual block-break fixtures: two solid chunks and explicit block data, no generated realm, terrain, player or streamer
#define zox_tst_bb_chunks 2
#define zox_tst_bb_cases 4
entity zox_tst_bb_manager = 0;
entity zox_tst_bb_tilemap = 0;
entity zox_tst_bb_parent = 0;
entity zox_tst_bb_chunk[zox_tst_bb_chunks];
byte zox_tst_bb_solid = 1;
int zox_tst_bb_stage = 0;

static inline entity zox_tst_bb_spawn(ecs* world, int index) {
    const int3 position = { index, 0, 0 };
    const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_bb_parent, position, terrain_depth);
    zox_add(chunk, SunnyChunk);
    zox_add(chunk, BottomChunk);
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    VoxelNode* voxels = zox_getm(chunk, VoxelNode);
    collapse_VoxelNode(voxels);
    voxels->value = zox_tst_bb_solid;
    zox_octree_lock_end(lock);
    zox_setv(chunk, GenerateChunk, zox_generate_terrain_sunlight);
    zox_tst_bb_chunk[index] = chunk;
    return chunk;
}

static inline void zox_tst_bb_unload(ecs* world, int index) {
    const entity chunk = zox_tst_bb_chunk[index];
    if (!zox_valid(chunk)) {
        return;
    }
    const int3 position = { index, 0, 0 };
    chunk3_unload(world, chunk, zox_get_mut(zox_tst_bb_parent, ChunkLinks), position, 0);
    zox_tst_bb_chunk[index] = 0;
}

static inline byte zox_tst_bb_settled(ecs* world) {
    return zox_valid(zox_tst_bb_parent) && !zox_tst_chunks_busy(world, zox_tst_bb_parent);
}

static inline entity zox_tst_bb_ready(ecs* world) {
    if (zox_tst_bb_stage == 0) {
        zox_tst_bb_manager = zox_tst_blocks_manager(world);
        const entity block = zox_tst_blocks_add(world, zox_tst_bb_manager, zox_block_material_solid,
            (color) { 120, 100, 80, 255 });
        const float2 health = { 2, 2 };
        zox_setv(block, BlockHealth, health);
        zox_tst_bb_solid = zox_getv(block, BlockIndex);
        zox_tst_bb_stage = 1;
        return 0;
    }
    if (zox_tst_bb_stage == 1) {
        zox_tst_bb_tilemap = zox_tst_blocks_tilemap(world, zox_tst_bb_manager);
        if (!zox_valid(zox_tst_bb_tilemap)) {
            zox_tst_waiting = "the block break tilemap";
            return 0;
        }
        zox_tst_bb_stage = 2;
        return 0;
    }
    if (zox_tst_bb_stage == 2) {
        zox_tst_bb_parent = spawn_chunk3_parent_textured(world, prefab_chunk3_parent, zox_tst_bb_manager,
            zox_tst_bb_manager, zox_tst_bb_tilemap, terrain_depth, 0.5f);
        for (int i = 0; i < zox_tst_bb_chunks; i++) {
            zox_tst_bb_spawn(world, i);
        }
        zox_tst_bb_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the two block-break chunks to settle";
    return zox_tst_bb_settled(world) ? zox_tst_bb_parent : 0;
}

static inline byte zox_tst_bb_voxel(ecs* world, entity chunk, byte3 position) {
    return getv_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), position);
}

static inline int3 zox_tst_bb_target(ecs* world, entity chunk, byte3 position) {
    const int3 at = zox_getv(chunk, ChunkPosition);
    const int side = octree_size(zox_getv(zox_tst_bb_parent, NodeDepth));
    return (int3) { at.x * side + position.x, at.y * side + position.y, at.z * side + position.z };
}

typedef struct {
    int3 target;
    int count;
    int read;
} zox_tst_bb_faces;
int zox_tst_bb_faces_read = 0;

static void zox_tst_bb_face_seen(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) world;
    (void) terrain;
    zox_tst_bb_faces* found = data;
    found->read++;
    int3 a, b;
    if (zox_tst_mesh_face_cells(face, &a, &b) < 3 &&
        ((int3_equals(a, found->target) && !int3_equals(b, found->target)) ||
        (int3_equals(b, found->target) && !int3_equals(a, found->target))))
    {
        found->count++;
    }
}

static inline int zox_tst_bb_faces_at(ecs* world, entity chunk, int3 target) {
    zox_tst_bb_faces found = { .target = target };
    if (zox_valid(chunk)) {
        zox_tst_chunk_mesh_faces(world, zox_tst_bb_parent, chunk, zox_tst_bb_face_seen, &found);
    }
    zox_tst_bb_faces_read = found.read;
    return found.count;
}

static inline entity zox_tst_bb_health_block(ecs* world, entity chunk, byte3 position) {
    const VoxelNode* leaf = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), position);
    return leaf && is_linked_VoxelNode(leaf) ? get_entity_VoxelNode(leaf) : 0;
}

// block_break_damage: a first hit makes health, a lethal hit removes its block and health
int zox_tst_bbd_stage = 0;
entity zox_tst_bbd_chunk = 0;
entity zox_tst_bbd_block = 0;
entity zox_tst_bbd_health = 0;
byte3 zox_tst_bbd_position;
float zox_tst_bbd_value = 0, zox_tst_bbd_max = 0;
byte zox_tst_bbd_air = 0, zox_tst_bbd_unlinked = 0;

byte zox_tst_block_break_damage_ready(ecs* world) {
    if (!zox_tst_bb_ready(world)) {
        return 0;
    }
    if (zox_tst_bbd_stage == 0) {
        const int side = octree_size(terrain_depth);
        zox_tst_bbd_chunk = zox_tst_bb_chunk[0];
        zox_tst_bbd_position = (byte3) { side / 2, side / 2, side / 2 };
        damage_terrain_block(world, zox_tst_bbd_chunk, zox_tst_bbd_position, 0.5f, float3_zero, float3_zero);
        zox_tst_bbd_stage = 1;
        return 0;
    }
    if (zox_tst_bbd_stage == 1) {
        zox_tst_waiting = "the first hit's block health";
        const entity block = zox_tst_bb_health_block(world, zox_tst_bbd_chunk, zox_tst_bbd_position);
        const entity health = zox_valid(block) ? zox_get_child_by_id(world, block, zox_id(StatState)) : 0;
        if (!zox_valid(block) || !zox_valid(health)) {
            return 0;
        }
        zox_tst_bbd_block = block;
        zox_tst_bbd_health = health;
        zox_tst_bbd_value = zox_getv(health, StatValue);
        zox_tst_bbd_max = zox_getv(health, StatValueMax);
        damage_terrain_block(world, zox_tst_bbd_chunk, zox_tst_bbd_position, zox_tst_bbd_value, float3_zero, float3_zero);
        zox_tst_bbd_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the lethal hit to remove its voxel and health";
    zox_tst_bbd_air = !zox_tst_bb_voxel(world, zox_tst_bbd_chunk, zox_tst_bbd_position);
    zox_tst_bbd_unlinked = !zox_tst_bb_health_block(world, zox_tst_bbd_chunk, zox_tst_bbd_position);
    return zox_tst_bbd_air && zox_tst_bbd_unlinked && !zox_valid(zox_tst_bbd_block) && !zox_valid(zox_tst_bbd_health);
}

void zox_tst_block_break_damage_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_bbd_stage == 2, "the hits stopped at stage [%i]", zox_tst_bbd_stage);
    zox_tst_check(zox_tst_bbd_value > 0 && zox_tst_bbd_value < zox_tst_bbd_max,
        "the first hit left health [%.2f] of [%.2f]", zox_tst_bbd_value, zox_tst_bbd_max);
    zox_tst_check(zox_tst_bbd_air, "the lethal hit left its voxel solid");
    zox_tst_check(zox_tst_bbd_unlinked, "the removed voxel still links its health block");
    zox_tst_check(!zox_valid(zox_tst_bbd_block) && !zox_valid(zox_tst_bbd_health),
        "the lethal hit left its block or health alive");
}

// block_break_dispatch: the first gpu dispatch and the settled cpu/gpu meshes contain only the edit's new geometry
int zox_tst_bbm_trial = 0, zox_tst_bbm_stage = 0;
entity zox_tst_bbm_chunk = 0, zox_tst_bbm_neighbor = 0;
byte3 zox_tst_bbm_position;
int3 zox_tst_bbm_target;
byte zox_tst_bbm_awaiting = 0;
int zox_tst_bbm_dispatches = 0;
int zox_tst_bbm_before[zox_tst_bb_cases], zox_tst_bbm_after[zox_tst_bb_cases];
int zox_tst_bbm_owned_before[zox_tst_bb_cases], zox_tst_bbm_remaining[zox_tst_bb_cases];
int zox_tst_bbm_grid[zox_tst_bb_cases];

static void zox_tst_bbm_position_for(ecs* world) {
    const int side = octree_size(terrain_depth);
    const int middle = side / 2;
    const int right = zox_tst_bbm_trial == 1;
    zox_tst_bbm_chunk = zox_tst_bb_chunk[right];
    zox_tst_bbm_neighbor = zox_tst_bb_chunk[!right];
    zox_tst_bbm_position = (byte3) { right ? 0 : side - 1, middle, middle + (zox_tst_bbm_trial == 1) };
    if (zox_tst_bbm_trial == 2) {
        zox_tst_bbm_chunk = zox_tst_bb_chunk[0];
        zox_tst_bbm_neighbor = zox_tst_bb_chunk[1];
        zox_tst_bbm_position = (byte3) { middle, middle, middle };
    } else if (zox_tst_bbm_trial == 3) {
        zox_tst_bbm_position = (byte3) { side - 1, side - 1, side - 1 };
    }
    zox_tst_bbm_target = zox_tst_bb_target(world, zox_tst_bbm_chunk, zox_tst_bbm_position);
}

static void zox_tst_bbm_dispatched(ecs* world, entity chunk, entity mesh, byte depth, const byte* grid) {
    if (!zox_tst_bbm_awaiting || chunk != zox_tst_bbm_chunk || zox_has(mesh, Disabled) ||
        depth != zox_getv(chunk, NodeDepth) || zox_tst_bb_voxel(world, chunk, zox_tst_bbm_position))
    {
        return;
    }
    zox_tst_bbm_awaiting = 0;
    zox_tst_bbm_dispatches++;
    const int length = (1 << depth) + 2;
    const int cell = ((zox_tst_bbm_position.x + 1) * length + zox_tst_bbm_position.y + 1) * length +
        zox_tst_bbm_position.z + 1;
    zox_tst_bbm_grid[zox_tst_bbm_trial] = grid[cell];
    zox_tst_bbm_remaining[zox_tst_bbm_trial] = punched_faces(world, chunk, zox_tst_bbm_position);
}

byte zox_tst_block_break_dispatch_ready(ecs* world) {
    if (!zox_tst_bb_ready(world)) {
        return 0;
    }
    if (zox_tst_bbm_stage == 0) {
        zox_tst_bbm_position_for(world);
        if (!zox_tst_bb_voxel(world, zox_tst_bbm_chunk, zox_tst_bbm_position)) {
            zox_tst_check(0, "dispatch case [%i] has no solid block", zox_tst_bbm_trial);
            return 1;
        }
        zox_tst_bbm_before[zox_tst_bbm_trial] = zox_tst_bb_faces_at(world, zox_tst_bbm_neighbor, zox_tst_bbm_target);
        zox_tst_bbm_owned_before[zox_tst_bbm_trial] = zox_tst_bb_faces_at(world, zox_tst_bbm_chunk, zox_tst_bbm_target);
        zox_tst_bbm_awaiting = zox_chunks3_gpu_meshing;
        damage_terrain_block(world, zox_tst_bbm_chunk, zox_tst_bbm_position, 100, float3_zero, float3_zero);
        zox_tst_bbm_stage = 1;
        return 0;
    }
    const byte voxel = zox_tst_bb_voxel(world, zox_tst_bbm_chunk, zox_tst_bbm_position);
    const int after = zox_tst_bbm_trial == 2 ? zox_tst_bb_faces_at(world, zox_tst_bbm_chunk, zox_tst_bbm_target) :
        zox_tst_bb_faces_at(world, zox_tst_bbm_neighbor, zox_tst_bbm_target);
    const int expected = zox_tst_bbm_trial == 2 ? 6 : 1;
    const int remaining = zox_chunks3_gpu_meshing ? punched_faces(world, zox_tst_bbm_chunk, zox_tst_bbm_position) : 0;
    const int busy = zox_tst_chunks_busy(world, zox_tst_bb_parent);
    static char waiting[256];
    snprintf(waiting, sizeof(waiting), "case [%i] voxel [%u] awaiting [%i] dispatches [%i] neighbour faces [%i] of [%i] remaining [%i] busy [%i] damage queue [%i]",
        zox_tst_bbm_trial, voxel, zox_tst_bbm_awaiting, zox_tst_bbm_dispatches, after, zox_tst_bb_faces_read, remaining, busy,
        (int) zox_get(zox_tst_bbm_chunk, BlockDamageQueue)->count);
    zox_tst_waiting = waiting;
    if (voxel || zox_tst_bbm_awaiting) {
        return 0;
    }
    if (zox_chunks3_gpu_meshing && (zox_tst_bbm_grid[zox_tst_bbm_trial] || zox_tst_bbm_remaining[zox_tst_bbm_trial])) {
        return 1;
    }
    if (after != expected || remaining || busy) {
        return 0;
    }
    zox_tst_bbm_after[zox_tst_bbm_trial] = after;
    if (!zox_chunks3_gpu_meshing) {
        zox_tst_bbm_remaining[zox_tst_bbm_trial] = 0;
    }
    zox_tst_bbm_trial++;
    zox_tst_bbm_stage = 0;
    zox_tst_progress(zox_tst_bbm_trial);
    return zox_tst_bbm_trial == zox_tst_bb_cases;
}

void zox_tst_block_break_dispatch_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_bbm_trial == zox_tst_bb_cases, "removed [%i/%i] dispatch blocks", zox_tst_bbm_trial,
        zox_tst_bb_cases);
    for (int i = 0; i < zox_tst_bb_cases; i++) {
        const int expected = i == 2 ? 6 : 1;
        zox_tst_check(zox_tst_bbm_before[i] == 0 && zox_tst_bbm_after[i] == expected,
            "case [%i]'s exposed faces went [%i] to [%i], expected 0 to %i", i, zox_tst_bbm_before[i],
            zox_tst_bbm_after[i], expected);
        zox_tst_check(!zox_tst_bbm_remaining[i], "case [%i] kept [%i] faces owned by its removed voxel", i,
            zox_tst_bbm_remaining[i]);
        if (zox_chunks3_gpu_meshing) {
            zox_tst_check(!zox_tst_bbm_grid[i], "case [%i]'s first dispatch uploaded voxel [%i]", i, zox_tst_bbm_grid[i]);
        }
    }
    zox_tst_check(zox_tst_bbm_owned_before[0] == 0 && zox_tst_bbm_owned_before[1] == 0 &&
        zox_tst_bbm_owned_before[2] == 0 && zox_tst_bbm_owned_before[3] > 0,
        "the cases don't cover hidden and visible faces before a break");
    if (zox_chunks3_gpu_meshing) {
        zox_tst_check(zox_tst_bbm_dispatches == zox_tst_bb_cases, "checked [%i/%i] first gpu dispatches",
            zox_tst_bbm_dispatches, zox_tst_bb_cases);
    }
}

// block_break_streaming: direct unload and replacement around an edit, including an immediate return before dispatch
int zox_tst_bbs_trial = 0, zox_tst_bbs_stage = 0;
entity zox_tst_bbs_chunk = 0, zox_tst_bbs_neighbor = 0;
byte3 zox_tst_bbs_position;
int3 zox_tst_bbs_target;
int zox_tst_bbs_neighbor_index = 0;
byte zox_tst_bbs_awaiting = 0, zox_tst_bbs_returned = 0;
int zox_tst_bbs_dispatches = 0, zox_tst_bbs_faces[zox_tst_bb_cases - 1], zox_tst_bbs_remaining[zox_tst_bb_cases - 1];

static void zox_tst_bbs_return(ecs* world) {
    if (!zox_valid(zox_tst_bb_chunk[zox_tst_bbs_neighbor_index])) {
        zox_tst_bb_spawn(world, zox_tst_bbs_neighbor_index);
    }
    zox_tst_bbs_neighbor = zox_tst_bb_chunk[zox_tst_bbs_neighbor_index];
    zox_tst_bbs_returned = 1;
}

static void zox_tst_bbs_dispatched(ecs* world, entity chunk, entity mesh, byte depth, const byte* grid) {
    (void) grid;
    if (!zox_tst_bbs_awaiting || chunk != zox_tst_bbs_chunk || zox_has(mesh, Disabled) ||
        depth != zox_getv(chunk, NodeDepth) || zox_tst_bb_voxel(world, chunk, zox_tst_bbs_position))
    {
        return;
    }
    zox_tst_bbs_awaiting = 0;
    zox_tst_bbs_dispatches++;
}

byte zox_tst_block_break_streaming_ready(ecs* world) {
    if (zox_tst_bbs_trial == 0 && zox_tst_bbs_stage == 0 && !zox_tst_bb_ready(world)) {
        return 0;
    }
    if (zox_tst_bbs_stage == 0) {
        if (!zox_tst_bb_settled(world)) {
            return 0;
        }
        const int side = octree_size(terrain_depth);
        const int right = zox_tst_bbs_trial == 1;
        zox_tst_bbs_chunk = zox_tst_bb_chunk[right];
        zox_tst_bbs_neighbor_index = !right;
        zox_tst_bbs_neighbor = zox_tst_bb_chunk[zox_tst_bbs_neighbor_index];
        zox_tst_bbs_position = (byte3) { right ? 0 : side - 1, side / 2, side / 2 + zox_tst_bbs_trial };
        zox_tst_bbs_target = zox_tst_bb_target(world, zox_tst_bbs_chunk, zox_tst_bbs_position);
        zox_tst_bbs_awaiting = zox_chunks3_gpu_meshing;
        zox_tst_bbs_returned = 0;
        damage_terrain_block(world, zox_tst_bbs_chunk, zox_tst_bbs_position, 100, float3_zero, float3_zero);
        zox_tst_bb_unload(world, zox_tst_bbs_neighbor_index);
        if (zox_tst_bbs_trial == 2) {
            zox_tst_bbs_return(world);
        }
        zox_tst_bbs_stage = 1;
        return 0;
    }
    const byte voxel = zox_tst_bb_voxel(world, zox_tst_bbs_chunk, zox_tst_bbs_position);
    const int current_faces = zox_tst_bb_faces_at(world, zox_tst_bbs_neighbor, zox_tst_bbs_target);
    const int current_remaining = zox_chunks3_gpu_meshing ? punched_faces(world, zox_tst_bbs_chunk, zox_tst_bbs_position) : 0;
    const int busy = zox_tst_chunks_busy(world, zox_tst_bb_parent);
    static char waiting[256];
    snprintf(waiting, sizeof(waiting), "case [%i] voxel [%u] awaiting [%i] dispatches [%i] returned [%i] faces [%i] remaining [%i] busy [%i]",
        zox_tst_bbs_trial, voxel, zox_tst_bbs_awaiting, zox_tst_bbs_dispatches, zox_tst_bbs_returned, current_faces,
        current_remaining, busy);
    zox_tst_waiting = waiting;
    if (voxel) {
        return 0;
    }
    if (!zox_tst_bbs_returned) {
        if (zox_tst_bbs_awaiting && busy) {
            return 0;
        }
        zox_tst_bbs_return(world);
        return 0;
    }
    if (zox_tst_bbs_awaiting) {
        return 0;
    }
    const int faces = current_faces;
    const int remaining = current_remaining;
    if (faces != 1 || remaining || busy) {
        return 0;
    }
    zox_tst_bbs_faces[zox_tst_bbs_trial] = faces;
    zox_tst_bbs_remaining[zox_tst_bbs_trial] = remaining;
    zox_tst_bbs_trial++;
    zox_tst_bbs_stage = 0;
    zox_tst_progress(zox_tst_bbs_trial);
    return zox_tst_bbs_trial == zox_tst_bb_cases - 1;
}

void zox_tst_block_break_streaming_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_bbs_trial == zox_tst_bb_cases - 1, "finished [%i/3] streaming breaks", zox_tst_bbs_trial);
    for (int i = 0; i < zox_tst_bb_cases - 1; i++) {
        zox_tst_check(zox_tst_bbs_faces[i] == 1, "streaming case [%i] settled with [%i] neighbour faces", i,
            zox_tst_bbs_faces[i]);
        zox_tst_check(!zox_tst_bbs_remaining[i], "streaming case [%i] kept [%i] stale faces", i,
            zox_tst_bbs_remaining[i]);
    }
    if (zox_chunks3_gpu_meshing) {
        zox_tst_check(zox_tst_bbs_dispatches == zox_tst_bb_cases - 1, "checked [%i/3] streaming dispatches",
            zox_tst_bbs_dispatches);
    }
}

void zox_tst_block_break_manual_setup() {
    zox_tst_world_setup();
    test_gpu_chunk_dispatched = zox_tst_bbm_dispatched;
}

void zox_tst_block_break_streaming_setup() {
    zox_tst_world_setup();
    test_gpu_chunk_dispatched = zox_tst_bbs_dispatched;
}
