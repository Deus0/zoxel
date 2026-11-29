// tst: oil_flow, oil is a liquid as water is, its own (src/terrains/voxel/fun/water.c liquids, zox_block_material_oil)
//  - the realm has oil: its own material, walked through, light passing; its flowing blocks link it (LiquidLink)
//  - no player: in an all air chunk (air_chunk.c), a floor of bricks 13 x 13 (local y 3), an oil source 2 over it at
//    x 3 and a water source at x 11 (z 7)
//  - each falls and spreads: the floor's blocks near each are their own liquid a level less a block (oil by the oil,
//    water by the water), neither turns into the other
//  - its mesh and texture: tst chunk_uvs (lights/tst)
//  - run: bash bsh/tst.sh oil_flow
byte zox_tst_oil_stage = 0;
double zox_tst_oil_time = 0;
entity zox_tst_oil_chunk = 0;
int zox_tst_oil_wrong = -1, zox_tst_oil_mixed = -1;

byte zox_tst_oil_flow_ready(ecs* world) {
    zox_tst_world_ready(world);
    const entity terrain = zox_tst_world_terrain;
    if (!terrain) {
        return 0;
    }
    zox_tst_progress(zox_tst_oil_stage * 100 + (int) (zox_current_time - zox_tst_oil_time));
    const entity realm = zox_tst_world_realm;
    const entity oil = zox_get_child_by_id(world, realm, zox_id(BlockOil));
    const entity water = zox_get_child_by_id(world, realm, zox_id(BlockWater));
    if (zox_tst_oil_stage == 0) {
        zox_tst_oil_chunk = zox_tst_streamed_air_chunk(world);
        if (!zox_tst_oil_chunk) {
            return 0;
        }
        zox_tst_check(zox_valid(oil) && zox_valid(water), "the realm has no oil [%i] or water [%i]", zox_valid(oil), zox_valid(water));
        if (!zox_valid(oil) || !zox_valid(water)) {
            return 1;
        }
        const entity bricks = zox_get_child_by_id(world, realm, zox_id(BlockBricks));
        VoxelNodeQueue* queue = zox_getm(zox_tst_oil_chunk, VoxelNodeQueue);
        for (int x = 1; x <= 13; x++) for (int z = 1; z <= 13; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_getv(bricks, BlockIndex), .position = (byte3) { x, 3, z } });
        }
        zox_tst_oil_stage = 1;
        zox_tst_oil_time = zox_current_time;
        return 0;
    }
    if (zox_tst_oil_stage == 1) {
        // the floor placed (its edits applied), not a fixed 1s
        zox_tst_waiting = "the floor, then the oil and water dropped on it";
        if (zox_get(zox_tst_oil_chunk, VoxelNodeQueue)->count || zox_has(zox_tst_oil_chunk, VoxelNodeDirty) ||
            zox_has(zox_tst_oil_chunk, ChunkUpdate)) {
            return zox_current_time - zox_tst_oil_time > 15;
        }
        VoxelNodeQueue* queue = zox_getm(zox_tst_oil_chunk, VoxelNodeQueue);
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_getv(oil, BlockIndex), .position = (byte3) { 3, 6, 7 } });
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_getv(water, BlockIndex), .position = (byte3) { 11, 6, 7 } });
        zox_tst_oil_stage = 2;
        zox_tst_oil_time = zox_current_time;
        return 0;
    }
    // till both have spread to their levels, 20s at most (not a fixed 5s: the flow steps by the clock, a slow
    //  machine's could still be going), then the checks say what's wrong
    zox_tst_waiting = "the oil and water to spread";
    WaterLevels levels;
    water_levels_get(world, realm, &levels);
    const byte oil_liquid = levels.liquid[zox_getv(oil, BlockIndex)];
    const byte water_liquid = levels.liquid[zox_getv(water, BlockIndex)];
    const VoxelNode* voxels = zox_get(zox_tst_oil_chunk, VoxelNode);
    const byte depth = zox_getv(zox_tst_oil_chunk, NodeDepth);
    zox_tst_oil_wrong = zox_tst_oil_mixed = 0;
    // the floor's blocks within 3 of each source (Manhattan), each its own liquid at its level
    for (int x = 1; x <= 13; x++) for (int z = 1; z <= 13; z++) {
        const int to_oil = abs(x - 3) + abs(z - 7), to_water = abs(x - 11) + abs(z - 7);
        const byte voxel = getv_VoxelNode(voxels, depth, (byte3) { x, 4, z });
        if (to_oil <= 3 || to_water <= 3) {
            const byte liquid = to_oil <= 3 ? oil_liquid : water_liquid;
            const byte level = zox_water_level_source - 1 - (to_oil <= 3 ? to_oil : to_water);
            if (!voxel_is_water(&levels, voxel) || levels.level[voxel] != level) {
                zox_tst_oil_wrong++;
            } else if (levels.liquid[voxel] != liquid) {
                zox_tst_oil_mixed++;
            }
        }
    }
    if ((zox_tst_oil_wrong || zox_tst_oil_mixed) && zox_current_time - zox_tst_oil_time < 20) {
        return 0;
    }
    zox_tst_oil_stage = 3;
    return 1;
}

void zox_tst_oil_flow_check(ecs* world) {
    const entity oil = zox_get_child_by_id(world, zox_tst_world_realm, zox_id(BlockOil));
    if (!zox_valid(oil)) {
        return;
    }
    zox_tst_check(zox_getv(oil, BlockMaterial) == zox_block_material_oil, "oil isn't its own material");
    zox_tst_check(zox_getv(oil, BlockCollider) == zox_block_air, "oil isn't walked through");
    zox_tst_check(zox_getv(oil, BlockLightPass), "oil stops light");
    zox_tst_check(zox_tst_oil_stage == 3, "no all air chunk at full detail was found");
    zox_log("[tst] [metric] oil_flow: [%i] floor blocks near a source not their level, [%i] the other liquid",
        zox_tst_oil_wrong, zox_tst_oil_mixed);
    zox_tst_check(!zox_tst_oil_wrong, "[%i] floor blocks near a source aren't its liquid a level less a block", zox_tst_oil_wrong);
    zox_tst_check(!zox_tst_oil_mixed, "[%i] floor blocks near a source are the other liquid", zox_tst_oil_mixed);
}
