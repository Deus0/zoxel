// tst: block_health, a hit block's health (fun/block_health.c): the realm's stats, regenerating, gone once full
//  - the test level, the player looks down and its ray's block is hit for half its least health
//  - its health entity (WorldBlock, linked from its voxel): a health stat and a health regen stat, each made from the
//      realm's (as a character's), the regen linked to its own health; its cracks a child
//  - its cracks a vox of the block's model drawn in its place: the chunk's mesh grid reads its voxel as air while
//      it's there (VoxelDrawn, chunks3 fun/drawn.c), its block again once healed
//  - it heals (stat_regen_system), its cracks' frame heading down with it, and once full it's removed: its voxel
//      unlinked, its stats and cracks gone, the block still there
//  - run: bash bsh/tst.sh block_health
int zox_tst_bh_stage = 0;
int zox_tst_bh_frames = 0;
entity zox_tst_bh_chunk = 0;
byte3 zox_tst_bh_position;
entity zox_tst_bh_block = 0;
entity zox_tst_bh_health = 0;
entity zox_tst_bh_regen = 0;
entity zox_tst_bh_crack = 0;
float zox_tst_bh_health_hit = 0;
float zox_tst_bh_health_max = 0;
byte zox_tst_bh_frame_hit = 0;
byte zox_tst_bh_frame_least = 255;
byte zox_tst_bh_realm_stats = 0;
byte zox_tst_bh_healed = 0;
byte zox_tst_bh_unlinked = 0;
byte zox_tst_bh_voxel_kept = 0;
int zox_tst_bh_grid_drawn = -1;     // the chunk's mesh grid at its voxel: while its cracks draw it, once healed
int zox_tst_bh_grid_healed = -1;

// the chunk's mesh grid (as its meshes are built, build_grid.c) at the block's voxel
static inline int zox_tst_bh_grid(ecs* world) {
    const byte depth = zox_getv(zox_tst_bh_chunk, NodeDepth);
    byte* buffer = malloc(voxel_grid_cells(depth));
    byte hides[256];
    memset(hides, 1, sizeof(hides));
    voxel_grid grid;
    chunk_voxel_grid(world, zox_tst_bh_chunk, depth, hides, buffer, &grid);
    const byte3 p = zox_tst_bh_position;
    const int value = buffer ? grid.voxels[voxel_grid_index(grid.length, p.x, p.y, p.z)] : -1;
    free(buffer);
    return value;
}

static inline entity zox_tst_bh_linked(ecs* world) {
    const VoxelNode* tree = zox_get(zox_tst_bh_chunk, VoxelNode);
    const VoxelNode* leaf = get_VoxelNode(tree, zox_getv(zox_tst_bh_chunk, NodeDepth), zox_tst_bh_position);
    return leaf && is_linked_VoxelNode(leaf) ? get_entity_VoxelNode(leaf) : 0;
}

byte zox_tst_block_health_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_bh_frames++;
    zox_tst_progress(zox_tst_bh_stage * 10000 + zox_tst_bh_frames);
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    if (zox_tst_bh_stage == 0) {
        zox_tst_waiting = "looking down, its ray on the ground";
        const entity skeleton = zox_get_link(world, character, SkeletonLink);
        const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
        const entity camera = zox_valid(head) ? zox_get_child_by_id(world, head, zox_id(Camera)) : 0;
        if (zox_valid(camera)) {
            // looking down at the ground (as tst coop_block_crack)
            float3 euler = quaternion_to_euler(zox_getv(camera, LocalRotation3D));
            const float3 ahead = float4_rotate_float3(euler_to_quaternion((float3) { 0.5f, euler.y, euler.z }), (float3) { 0, 0, -1 });
            euler.x = ahead.y < 0 ? 1.0f : -1.0f;
            zox_setv(camera, LocalRotation3D, euler_to_quaternion(euler));
        }
        const RaycastVoxelData* ray = zox_has(character, RaycastVoxelData) ? zox_get(character, RaycastVoxelData) : NULL;
        if (zox_tst_bh_frames < 60 || !ray || ray->result != rayhit_terrain || !zox_valid(ray->chunk) ||
            !zox_valid(ray->hit_block))
        {
            return zox_tst_bh_frames > 600;
        }
        zox_tst_bh_chunk = ray->chunk;
        zox_tst_bh_position = ray->positionl;
        const float least = zox_has(ray->hit_block, BlockHealth) ? zox_getv(ray->hit_block, BlockHealth).x : 1;
        zox_muter(ray->chunk, BlockDamageQueue, queue);
        a_BlockDamageQueue(queue, (BlockDamageUpdate) { .position = ray->positionl, .damage = 0.5f * least,
            .hit = ray->hit, .normal = ray->normal });
        zox_tst_bh_stage = 1;
        zox_tst_bh_frames = 0;
        return 0;
    }
    if (zox_tst_bh_stage == 1) {
        zox_tst_waiting = "its block health, its stats, its regen linked";
        const entity block = zox_tst_bh_linked(world);
        if (!zox_valid(block) || !zox_has(block, WorldBlock)) {
            return zox_tst_bh_frames > 60;
        }
        zox_tst_bh_block = block;
        zox_tst_bh_health = block_health_stat(world, block);
        zox_tst_bh_regen = zox_get_child_by_id(world, block, zox_id(StatRegen));
        zox_tst_bh_crack = block_health_crack(world, block);
        // the regen linked to its own health a frame on (stat_regen_system resolves the realm regen's link)
        if (!zox_valid(zox_tst_bh_health) || !zox_valid(zox_tst_bh_regen) || !zox_valid(zox_tst_bh_crack) ||
            zox_get_link(world, zox_tst_bh_regen, StatLink) != zox_tst_bh_health)
        {
            if (zox_tst_bh_frames == 60) {
                zox_log("[tst] block health [%lu]: health [%lu] regen [%lu] (linked to [%lu]) cracks [%lu]", block,
                    zox_tst_bh_health, zox_tst_bh_regen, zox_valid(zox_tst_bh_regen) ?
                    zox_get_link(world, zox_tst_bh_regen, StatLink) : 0, zox_tst_bh_crack);
            }
            return zox_tst_bh_frames > 60;
        }
        const entity terrain = zox_get_parent(world, zox_tst_bh_chunk);
        const entity realm = zox_get_link(world, terrain, RealmLink);
        const entity realm_health = get_realm_stat_by_id(world, realm, zox_id(StatHealth));
        zox_tst_bh_realm_stats = zox_valid(realm_health) && is_realm_stat_of(world, zox_tst_bh_health, realm_health) &&
            is_realm_stat_of(world, zox_tst_bh_regen, get_realm_regen_of(world, realm, realm_health));
        zox_tst_bh_health_hit = zox_getv(zox_tst_bh_health, StatValue);
        zox_tst_bh_health_max = zox_getv(zox_tst_bh_health, StatValueMax);
        zox_tst_bh_frame_hit = zox_getv(zox_tst_bh_crack, ModelFrameTarget);
        zox_tst_bh_grid_drawn = zox_has(block, VoxelDrawn) ? zox_tst_bh_grid(world) : -2;
        zox_log("[tst] block health [%.2f] of [%.2f], its cracks' frame [%i]", zox_tst_bh_health_hit,
            zox_tst_bh_health_max, zox_tst_bh_frame_hit);
        zox_tst_bh_stage = 2;
        zox_tst_bh_frames = 0;
        return 0;
    }
    zox_tst_waiting = "healed to full, its health removed";
    if (zox_valid(zox_tst_bh_crack)) {
        const byte frame = zox_getv(zox_tst_bh_crack, ModelFrameTarget);
        if (frame < zox_tst_bh_frame_least) {
            zox_tst_bh_frame_least = frame;
        }
    }
    if (zox_valid(zox_tst_bh_block)) {
        return 0;   // the test's timeout fails it
    }
    zox_tst_bh_healed = 1;
    zox_tst_bh_unlinked = !zox_tst_bh_linked(world);
    const VoxelNode* tree = zox_get(zox_tst_bh_chunk, VoxelNode);
    zox_tst_bh_voxel_kept = getv_VoxelNode(tree, zox_getv(zox_tst_bh_chunk, NodeDepth), zox_tst_bh_position) != 0;
    zox_tst_bh_grid_healed = zox_tst_bh_grid(world);
    zox_log("[tst] healed after [%i] frames, its cracks' frame down to [%i]", zox_tst_bh_frames, zox_tst_bh_frame_least);
    return 1;
}

void zox_tst_block_health_check(ecs* world) {
    zox_tst_check(zox_tst_bh_stage >= 1, "the player's ray never hit the ground");
    zox_tst_check(zox_tst_bh_stage >= 2, "no block health with a health, a regen (linked to it) and cracks");
    zox_tst_check(zox_tst_bh_realm_stats, "its health and regen aren't made from the realm's");
    zox_tst_check(zox_tst_bh_health_hit < zox_tst_bh_health_max, "its health [%.2f] of [%.2f] after a hit",
        zox_tst_bh_health_hit, zox_tst_bh_health_max);
    zox_tst_check(zox_tst_bh_healed, "it never healed to full and went");
    zox_tst_check(zox_tst_bh_frame_least < zox_tst_bh_frame_hit || zox_tst_bh_frame_hit == 0,
        "its cracks' frame stayed [%i] as it healed", zox_tst_bh_frame_hit);
    zox_tst_check(zox_tst_bh_unlinked, "its voxel still linked once healed");
    zox_tst_check(zox_tst_bh_voxel_kept, "the block went with its health");
    zox_tst_check(zox_tst_bh_grid_drawn == 0, "while its cracks drew it the chunk's grid read its voxel [%i] (0 air, -2 not VoxelDrawn)",
        zox_tst_bh_grid_drawn);
    zox_tst_check(zox_tst_bh_grid_healed > 0, "healed, the chunk's grid read its voxel [%i], not its block",
        zox_tst_bh_grid_healed);
    zox_tst_check(!zox_valid(zox_tst_bh_health) && !zox_valid(zox_tst_bh_regen) && !zox_valid(zox_tst_bh_crack),
        "its stats or cracks outlived it");
}
