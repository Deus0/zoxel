// tst: landfill_refine, a chunk generated coarse then refined as the stream comes keeps none of its coarse voxels above
//  its land
//  - landfill fills a refined chunk's voxels at its finer depth over its coarse ones, not cleared first (less work): a
//    coarse cell solid past its column's height, left solid where finer it's air, would be land above the land
//  - world generation is what's tested, so a generated world: a world of its own (zox_tst_world_ready, seed 666), a
//    streamer at its middle, settled; the chunks drawn coarse noted; the streamer moved 3 chunks, the ones it nears refine
//  - each refined chunk: no landfill block (soil, sand, stone, obsidian) above its column's height (its tunk's HeightMap,
//    at its depth)
//  - run: bash bsh/tst.sh landfill_refine
#define zox_tst_lr_max 4096
byte zox_tst_lr_stage = 0;
int zox_tst_lr_frames = 0, zox_tst_lr_settled = 0;
entity zox_tst_lr_streamer = 0;
int zox_tst_lr_count = 0;
entity zox_tst_lr_chunks[zox_tst_lr_max];
byte zox_tst_lr_depths[zox_tst_lr_max];
int zox_tst_lr_refined = 0, zox_tst_lr_checked = 0, zox_tst_lr_stale = 0, zox_tst_lr_unmatched = 0;

// the terrain settled: nothing streaming, generating, meshing or lighting, 10 frames running
static inline byte zox_tst_lr_settle(ecs* world, entity terrain) {
    zox_tst_lr_settled = zox_tst_terrain_busy(world, terrain) ? 0 : zox_tst_lr_settled + 1;
    return zox_tst_lr_settled >= 10;
}

// a landfill block (soil, sand, stone, obsidian): what it fills a column with up to its height
static inline byte zox_tst_lr_landfilled(ecs* world, entity block) {
    return zox_valid(block) && (zox_has(block, BlockSoil) || zox_has(block, BlockSand) || zox_has(block, BlockStone) ||
        zox_has(block, BlockObsidian));
}

// a refined chunk's landfill blocks above its columns' heights
static inline void zox_tst_lr_check_chunk(ecs* world, entity terrain, entity chunk) {
    const entity tunk = zox_get_link(world, chunk, TunkLink);
    if (!zox_valid(tunk) || !zox_has(tunk, HeightMap)) {
        return;
    }
    const byte full = zox_getv(terrain, NodeDepth);
    const byte depth = zox_getv(chunk, NodeDepth);
    const int length = octree_size(depth), shift = full - depth;
    const HeightMap* heights = zox_get(tunk, HeightMap);
    if (heights->length != length * length) {
        zox_tst_lr_unmatched++;     // its tunk's heights at another depth than its voxels
        return;
    }
    const BlockLinks* blocks = zox_get(zox_get_parent(world, terrain), BlockLinks);
    const int3 origin = chunk_position_to_block_position(zox_getv(chunk, ChunkPosition), full);
    const VoxelNode* voxels = zox_get(chunk, VoxelNode);
    zox_tst_lr_checked++;
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const int height = heights->value[z * length + x];
        for (int y = 0; y < length; y++) {
            if (origin.y + (y << shift) <= height) {
                continue;
            }
            const byte voxel = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
            if (voxel && voxel <= blocks->length && zox_tst_lr_landfilled(world, blocks->value[voxel - 1])) {
                zox_tst_lr_stale++;
                if (zox_tst_lr_stale <= 6) {
                    const int3 p = zox_getv(chunk, ChunkPosition);
                    zox_log("[tst] landfill_refine: chunk [%i %i %i] depth [%i] voxel [%i %i %i] at height [%i] is land, its column's"
                        " height [%i]", p.x, p.y, p.z, depth, x, y, z, origin.y + (y << shift), height);
                }
            }
        }
    }
}

byte zox_tst_landfill_refine_ready(ecs* world) {
    zox_tst_lr_frames++;
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    zox_tst_progress(zox_tst_lr_stage * 100000 + zox_tst_terrain_busy(world, terrain));
    if (zox_tst_lr_stage == 0) {
        zox_tst_lr_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { chunk * 0.5f, chunk, chunk * 0.5f });
        zox_setv(zox_tst_lr_streamer, StreamerLevel, 1);
        zox_tst_lr_stage = 1;
        zox_tst_lr_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the stream to settle";
    if (zox_tst_lr_frames < 10 || !zox_tst_lr_settle(world, terrain)) {
        return 0;
    }
    if (zox_tst_lr_stage == 1) {
        // the chunks drawn coarse, then the streamer moved toward some of them
        const byte full = zox_getv(terrain, NodeDepth);
        iter it = zox_children(world, terrain);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                const entity e = it.entities[i];
                if (zox_has(e, Chunk3) && zox_getv(e, NodeDepth) < full && zox_tst_lr_count < zox_tst_lr_max) {
                    zox_tst_lr_chunks[zox_tst_lr_count] = e;
                    zox_tst_lr_depths[zox_tst_lr_count++] = zox_getv(e, NodeDepth);
                }
            }
        }
        zox_setv(zox_tst_lr_streamer, Position3D, ((float3) { chunk * 3.5f, chunk, chunk * 0.5f }));
        zox_tst_lr_stage = 2;
        zox_tst_lr_frames = 0;
        zox_tst_lr_settled = 0;
        return 0;
    }
    for (int i = 0; i < zox_tst_lr_count; i++) {
        const entity e = zox_tst_lr_chunks[i];
        if (zox_valid(e) && zox_getv(e, NodeDepth) > zox_tst_lr_depths[i]) {
            zox_tst_lr_refined++;
            zox_tst_lr_check_chunk(world, terrain, e);
        }
    }
    return 1;
}

void zox_tst_landfill_refine_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] landfill_refine [%i] chunks coarse, [%i] refined, [%i] checked ([%i] heights at another depth), "
        "[%i] landfill voxels above their land", zox_tst_lr_count, zox_tst_lr_refined, zox_tst_lr_checked, zox_tst_lr_unmatched,
        zox_tst_lr_stale);
    zox_tst_check(zox_tst_lr_checked > 0, "no refined chunk was checked (coarse [%i], refined [%i])", zox_tst_lr_count,
        zox_tst_lr_refined);
    zox_tst_check(!zox_tst_lr_stale, "[%i] landfill voxels above their column's height: a coarse cell's left over",
        zox_tst_lr_stale);
}

void zox_tsts_heights(ecs* world) {
    (void) world;
    zox_tst_add("landfill_refine", zox_tst_landfill_refine_ready, zox_tst_landfill_refine_check, 120);
    zox_tst_set_setup("landfill_refine", NULL, 1);
}
