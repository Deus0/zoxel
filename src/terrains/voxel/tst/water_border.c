// tst: water_border, water across a chunk's border draws no faces between its two halves (see through, they show)
//  - an all air chunk (air_chunk.c) and its +x neighbour: a water block each side of their border, in a trough of
//    bricks open at the top (it stays), meshed as the build meshes (vulkan gpu, gl cpu; --gpu_meshing / --cpu_meshing)
//  - checked as stream_seams does (seams.c, faces read from the meshes), the two chunks' borders: no faces owed and
//    missing, no hidden faces drawn, water's or bricks' (the chunks are at one depth: none's from a lod); the whole
//    world's hidden faces logged (they depend on its seed: a run failed on another chunk's)
//  - play test 2026-11-28: water drew faces between chunks (vulkan, gpu meshing)
//  - run: bash bsh/tst.sh water_border (--vulkan for gpu meshing)
byte zox_tst_wborder_stage = 0;
double zox_tst_wborder_time = 0, zox_tst_wborder_settled = 0;
entity zox_tst_wborder_chunks[2];

// a block each side of the border (x side - 1 in the first, 0 in its +x neighbour), bricks under, beside and at the ends
static inline void zox_tst_wborder_place(ecs* world, entity chunk, int side, byte first, byte water, byte bricks) {
    const int x = first ? side - 1 : 0, end = first ? side - 2 : 1;
    const byte y = 8, z = 8;
    VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
    const int4 pool[] = { { x, y, z, water }, { x, y - 1, z, bricks }, { x, y, z - 1, bricks }, { x, y, z + 1, bricks },
        { end, y, z, bricks } };
    for (byte i = 0; i < 5; i++) {
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = pool[i].w, .position = (byte3) { pool[i].x, pool[i].y, pool[i].z } });
    }
}

byte zox_tst_water_border_ready(ecs* world) {
    const entity air = zox_tst_streamed_air_chunk(world);
    if (!air) {
        return 0;
    }
    const entity terrain = zox_tst_world_terrain;
    const entity realm = zox_tst_world_realm;
    zox_tst_progress(zox_tst_wborder_stage * 1000 + (int) (zox_current_time - zox_tst_wborder_time));
    if (zox_tst_wborder_stage == 0) {
        const int3 p = zox_getv(air, ChunkPosition);
        const entity next = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, (int3) { p.x + 1, p.y, p.z });
        zox_tst_waiting = "the air chunk's +x neighbour, at its depth";
        if (!zox_valid(next) || !zox_has(next, VoxelNodeQueue) || zox_getv(next, NodeDepth) != zox_getv(air, NodeDepth)) {
            return 0;
        }
        const entity water = zox_get_child_by_id(world, realm, zox_id(BlockWater));
        const entity bricks = zox_get_child_by_id(world, realm, zox_id(BlockBricks));
        zox_tst_check(zox_valid(water) && zox_valid(bricks), "the realm has no water or bricks block");
        if (!zox_valid(water) || !zox_valid(bricks)) {
            return 1;
        }
        const int side = octree_size(zox_getv(air, NodeDepth));
        zox_tst_wborder_chunks[0] = air;
        zox_tst_wborder_chunks[1] = next;
        for (byte i = 0; i < 2; i++) {
            zox_tst_wborder_place(world, zox_tst_wborder_chunks[i], side, i == 0, zox_getv(water, BlockIndex),
                zox_getv(bricks, BlockIndex));
        }
        zox_tst_wborder_stage = 1;
        zox_tst_wborder_time = zox_current_time;
        return 0;
    }
    // both chunks' water and bricks meshed, settled a moment
    zox_tst_waiting = "both chunks' water and bricks meshes";
    for (byte i = 0; i < 2; i++) {
        int water, solid, water_meshes;
        zox_tst_water_vertices(world, zox_tst_wborder_chunks[i], &water, &solid, &water_meshes);
        if (!water_meshes || zox_has(zox_tst_wborder_chunks[i], ChunkUpdate) || chunk_meshes_loading(world, zox_tst_wborder_chunks[i])) {
            zox_tst_wborder_settled = 0;
            return zox_current_time - zox_tst_wborder_time > 20;
        }
    }
    if (!zox_tst_wborder_settled) {
        zox_tst_wborder_settled = zox_current_time;
    }
    return zox_current_time - zox_tst_wborder_settled > 1.5;
}

void zox_tst_water_border_check(ecs* world) {
    // the whole world's borders, logged: hidden faces between its chunks at one depth (behind solids, not seen)
    zox_tst_seam_reset();
    zox_tst_seam_result world_result = { 0 };
    zox_tst_seam_check(world, zox_tst_world_terrain, 0, &world_result);
    zox_log("[tst] [metric] water_border its world: [%i] borders, [%i] hidden faces drawn ([%i] between lods)",
        world_result.pairs, world_result.extra, world_result.extra_lod);
    // the pool's two chunks' borders, checked (other chunks' depend on the world's seed)
    zox_tst_seam_reset();
    for (byte i = 0; i < 2; i++) {
        zox_tst_seam_slot(zox_tst_wborder_chunks[i])->candidate = 1;
    }
    zox_tst_seam_result result = { 0 };
    zox_tst_seam_check(world, zox_tst_world_terrain, 1, &result);
    zox_log("[tst] [metric] water_border [%s meshing]: [%i] borders, [%i] seams, [%i] hidden faces drawn ([%i] water, [%i] "
        "between lods)", zox_chunks3_gpu_meshing ? "gpu" : "cpu", result.pairs, result.missing, result.extra,
        result.extra_liquid, result.extra_lod);
    zox_tst_check(result.pairs, "no chunk borders compared");
    zox_tst_check(!result.missing, "[%i] border cells owed a face drawn without one", result.missing);
    zox_tst_check(!result.extra_liquid, "[%i] water faces drawn between chunks' water", result.extra_liquid);
    zox_tst_check(result.extra == result.extra_lod, "[%i] hidden faces drawn between chunks at one depth",
        result.extra - result.extra_lod);
}
