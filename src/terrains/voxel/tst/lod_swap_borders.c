// tst: lod_swap_borders, chunks swapping lods by hand never open a hole or flash dark, and every border is watertight
//  once they've swapped: stream_seams' and lod_light_flash's checks on data set by hand, the swaps in a set order
//  - a chunk3 parent of its own (lights/tst/chunk3_parent.c, 3 x 3 x 3 lit air chunks), a rolling surface filled by
//    hand from y 0 up to a height worked out by x and z: it crosses the borders in x, z and y (16), no world generation
//  - steps of lods by column (x, z), each swapped as streaming swaps one (stream.c: its RenderDepth, its neighbours'
//    sides opened, ChunkLodDirty started): coarser reuse the full voxels, back to full none are generated again
//  - every frame: no hole (a chunk that drew last frame draws nothing now, nor shows a built mesh), no dark swap (it
//    draws a different mesh whose lights never built), as tst lod_swap
//  - each step once settled (the fixture not busy, 3 frames): every border watertight (seams.c: no cell owed a face
//    and drawn without one), each chunk compared
//  - then overlapping: 10 swaps each 1 to 8 frames after the last (a chunk swapping again mid swap, its neighbours mid
//    theirs, as fast streaming does), settled on a mix of lods and checked, then on full and checked again
//  - lod_refine_borders: its chunks generated coarse (two depths under full) and refined, their voxels generated again
//    finer (the test generating them, from the same heights, as landfill would) and relit: as far chunks grow finer as
//    a player comes; lod_refine_overlap the same, overlapping from the start (refines beside refines)
//  - run: bash bsh/tst.sh lod_swap_borders (lod_refine_borders, lod_refine_overlap; --vulkan for gpu meshing)
#define zox_tst_lsb_steps 6
#define zox_tst_lsb_chunks 27
byte zox_tst_lsb_stage = 0;
byte zox_tst_lsb_refine = 0;            // generated coarse, refined: voxels generated again finer
byte zox_tst_lsb_overlap_first = 0;     // straight to the overlapping swaps
byte zox_tst_lsb_solid = 0;             // the solid block it fills with
int zox_tst_lsb_step = 0, zox_tst_lsb_frames = 0, zox_tst_lsb_settled = 0;
int zox_tst_lsb_holes = 0, zox_tst_lsb_dark = 0, zox_tst_lsb_swaps = 0;
#define zox_tst_lsb_quick 10
#define zox_tst_lsb_checks (zox_tst_lsb_steps + 2)  // each step's, then the overlap's settled on a mix, then on full
static const int zox_tst_lsb_quick_frames[zox_tst_lsb_quick] = { 1, 2, 3, 5, 8, 1, 2, 3, 5, 8 };
int zox_tst_lsb_quick_index = 0, zox_tst_lsb_checked = 0;
int zox_tst_lsb_missing[zox_tst_lsb_checks], zox_tst_lsb_unready[zox_tst_lsb_checks], zox_tst_lsb_pairs[zox_tst_lsb_checks];
entity zox_tst_lsb_chunk[zox_tst_lsb_chunks], zox_tst_lsb_drew[zox_tst_lsb_chunks];

// a step's depth for a column: 0 all full; 1 x 0 a depth coarser; 2 x 0 two, x 1 one; 3 a checkerboard; 4 all two
//  coarser; 5 all full again
static inline byte zox_tst_lsb_depth(int step, int x, int z) {
    const byte full = terrain_depth;
    // refining: from all two coarser, x 0 to full, x 1 a depth finer, a checkerboard of full, all full; then coarser
    if (zox_tst_lsb_refine) {
        switch (step) {
            case 0: return full - 2;
            case 1: return x == 0 ? full : full - 2;
            case 2: return x == 0 ? full : (x == 1 ? full - 1 : full - 2);
            case 3: return ((x + z) & 1) ? full : full - 1;
            case 4: return full;
            default: return full - 2;
        }
    }
    switch (step) {
        case 1: return x == 0 ? full - 1 : full;
        case 2: return x == 0 ? full - 2 : (x == 1 ? full - 1 : full);
        case 3: return ((x + z) & 1) ? full - 1 : full;
        case 4: return full - 2;
        default: return full;
    }
}

// the surface's height at a world voxel column: 3 to 21, over the y 16 border and under it
static inline int zox_tst_lsb_height(int x, int z) {
    return 12 + (int) floorf(5 * sinf(x * 0.4f) + 4 * cosf(z * 0.33f));
}

// generated: a chunk's voxels made again at its depth from the heights (as landfill: a voxel's column sampled at its
//  corner), its tree emptied first, then its sunlight (as a generated chunk goes on to)
static inline void zox_tst_lsb_generate(ecs* world, entity chunk, byte solid) {
    const int side = octree_size(terrain_depth);
    const int3 c = zox_getv(chunk, ChunkPosition);
    const byte depth = zox_getv(chunk, NodeDepth);
    const int length = octree_size(depth), scale = 1 << (terrain_depth - depth);
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    VoxelNode* voxels = zox_getm(chunk, VoxelNode);
    collapse_VoxelNode(voxels);
    voxels->value = 0;
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const int height = zox_tst_lsb_height(c.x * side + x * scale, c.z * side + z * scale);
        for (int y = 0; y < length; y++) {
            const int world_y = c.y * side + y * scale;
            if (world_y >= 0 && world_y <= height) {
                set_clean_VoxelNode(voxels, depth, (byte3) { x, y, z }, solid);
            }
        }
    }
    zox_octree_lock_end(lock);
    zox_setv(chunk, GenerateChunk, zox_generate_terrain_sunlight);
}

// a refine's generation (chunk_lod_system: GenerateChunk landfill, its NodeDepth finer), done as landfill would
static inline void zox_tst_lsb_generating(ecs* world) {
    for (int i = 0; i < zox_tst_lsb_chunks; i++) {
        const entity chunk = zox_tst_lsb_chunk[i];
        if (zox_valid(chunk) && zox_has(chunk, GenerateChunk) && zox_getv(chunk, GenerateChunk) == zox_generate_terrain_landfill) {
            zox_tst_lsb_generate(world, chunk, zox_tst_lsb_solid);
        }
    }
}

// all two coarser to start (lod_refine_*)
static byte zox_tst_lsb_coarse(int3 position) {
    (void) position;
    return terrain_depth - 2;
}

void zox_tst_lod_refine_borders_setup() {
    zox_tst_lsb_refine = 1;
    zox_tst_chunks_depth = zox_tst_lsb_coarse;
}

void zox_tst_lod_refine_overlap_setup() {
    zox_tst_lod_refine_borders_setup();
    zox_tst_lsb_overlap_first = 1;
}

// a block at a world voxel position, in its chunk at full depth
static inline void zox_tst_lsb_set(ecs* world, int3 p, byte value) {
    const int side = octree_size(terrain_depth);
    const int3 c = { (int) floorf((float) p.x / side), (int) floorf((float) p.y / side), (int) floorf((float) p.z / side) };
    const entity chunk = zox_tst_chunk_at(world, c);
    if (zox_valid(chunk)) {
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value,
            .position = (byte3) { p.x - c.x * side, p.y - c.y * side, p.z - c.z * side } });
    }
}

// each chunk to its step's depth, as streaming swaps one (stream.c)
static inline void zox_tst_lsb_swap(ecs* world, int step) {
    for (int i = 0; i < zox_tst_lsb_chunks; i++) {
        const entity chunk = zox_tst_lsb_chunk[i];
        const int3 p = zox_getv(chunk, ChunkPosition);
        const byte depth = zox_tst_lsb_depth(step, p.x, p.z);
        if (zox_getv(chunk, RenderDepth) == depth) {
            continue;
        }
        zox_setv(chunk, RenderDepth, depth);
        chunk_neighbors_rebuild_sides(world, chunk);
        zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_start);
    }
}

// a frame's holes and dark swaps (tst lod_swap's rules: zox_tst_ls_drawn, zox_tst_ls_shows_built)
static inline void zox_tst_lsb_frame(ecs* world) {
    for (int i = 0; i < zox_tst_lsb_chunks; i++) {
        const entity chunk = zox_tst_lsb_chunk[i];
        const entity mesh = zox_tst_ls_drawn(world, chunk);
        const entity last = zox_tst_lsb_drew[i];
        if (last && mesh != last) {
            if (!mesh) {
                if (!zox_tst_ls_shows_built(world, chunk)) {
                    zox_tst_lsb_holes++;
                    if (zox_tst_lsb_holes <= 6) {
                        const int3 p = zox_getv(chunk, ChunkPosition);
                        zox_log("[tst] lod_swap_borders: a hole, chunk [%i %i %i] step [%i] lod dirty [%i] depth [%i]", p.x, p.y,
                            p.z, zox_tst_lsb_step, zox_getv(chunk, ChunkLodDirty), zox_getv(chunk, RenderDepth));
                    }
                }
            } else {
                zox_tst_lsb_swaps++;
                if (!zox_has(mesh, MeshColorsBuilt)) {
                    zox_tst_lsb_dark++;
                    if (zox_tst_lsb_dark <= 6) {
                        const int3 p = zox_getv(chunk, ChunkPosition);
                        zox_log("[tst] lod_swap_borders: a dark swap, chunk [%i %i %i] step [%i] its new mesh at depth [%i]", p.x,
                            p.y, p.z, zox_tst_lsb_step, zox_getv(mesh, RenderDepth));
                    }
                }
            }
        }
        zox_tst_lsb_drew[i] = mesh;
    }
}

byte zox_tst_lod_swap_borders_ready(ecs* world) {
    zox_tst_lsb_frames++;
    zox_tst_progress(zox_tst_lsb_stage * 100000 + zox_tst_lsb_checked * 1000 + zox_tst_lsb_quick_index * 10 +
        (zox_tst_chunks_parent ? zox_tst_chunks_busy(world, zox_tst_chunks_parent) : 0));
    if (zox_tst_lsb_stage >= 2) {
        zox_tst_lsb_frame(world);
    }
    if (zox_tst_lsb_refine && zox_tst_lsb_stage >= 1) {
        zox_tst_lsb_generating(world);
    }
    const entity parent = zox_tst_chunk3_parent_ready(world);
    if (zox_tst_lsb_stage == 0) {
        if (!parent) {
            return 0;
        }
        const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        zox_tst_lsb_solid = solid;
        zox_tst_check(solid, "the realm has no solid block");
        if (!solid) {
            return 1;
        }
        int n = 0;
        for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
            zox_tst_lsb_chunk[n++] = zox_tst_chunk_at(world, (int3) { x, y, z });
        }
        if (zox_tst_lsb_refine) {
            // generated coarse, at their depth, as streaming generates far chunks
            for (int i = 0; i < zox_tst_lsb_chunks; i++) {
                zox_tst_lsb_generate(world, zox_tst_lsb_chunk[i], solid);
            }
        } else {
            const int side = octree_size(terrain_depth);
            for (int x = -side; x < 2 * side; x++) for (int z = -side; z < 2 * side; z++) {
                const int height = zox_tst_lsb_height(x, z);
                for (int y = 0; y <= height; y++) {
                    zox_tst_lsb_set(world, (int3) { x, y, z }, solid);
                }
            }
        }
        zox_tst_lsb_stage = 1;
        zox_tst_lsb_frames = 0;
        return 0;
    }
    // overlapping: the next swap a set few frames after the last, not settled
    if (zox_tst_lsb_stage == 3) {
        zox_tst_waiting = "the overlapping swaps";
        if (zox_tst_lsb_frames < zox_tst_lsb_quick_frames[zox_tst_lsb_quick_index]) {
            return 0;
        }
        zox_tst_lsb_quick_index++;
        // the last onto a mix of lods (the checkerboard), settled then checked
        zox_tst_lsb_swap(world, zox_tst_lsb_quick_index >= zox_tst_lsb_quick ? 3 : 1 + zox_tst_lsb_quick_index % 4);
        zox_tst_lsb_frames = 0;
        if (zox_tst_lsb_quick_index >= zox_tst_lsb_quick) {
            zox_tst_lsb_stage = 4;
            zox_tst_lsb_settled = 0;
        }
        return 0;
    }
    // each check: settled (not busy 3 frames running), its borders checked, then the next swaps
    zox_tst_waiting = "the chunks swapped and settled";
    zox_tst_lsb_settled = parent && zox_tst_lsb_frames > 2 ? zox_tst_lsb_settled + 1 : 0;
    if (zox_tst_lsb_settled < 3) {
        return 0;
    }
    if (zox_tst_lsb_stage == 1) {
        // the surface built: from here every frame is watched
        zox_tst_lsb_stage = 2;
        zox_tst_lsb_step = 0;
        if (zox_tst_lsb_overlap_first) {
            // straight to overlapping once this first (all coarse) is checked, as the last step's would be
            zox_tst_lsb_checked = zox_tst_lsb_steps - 1;
            zox_tst_lsb_step = zox_tst_lsb_steps - 1;
        }
    }
    zox_tst_seam_reset();
    zox_tst_seam_result result = { 0 };
    zox_tst_seam_check(world, parent, 0, &result);
    zox_tst_lsb_missing[zox_tst_lsb_checked] = result.missing;
    zox_tst_lsb_unready[zox_tst_lsb_checked] = result.unready;
    zox_tst_lsb_pairs[zox_tst_lsb_checked] = result.pairs;
    zox_tst_lsb_checked++;
    zox_tst_seam_reset();
    if (zox_tst_lsb_stage == 4) {
        // settled on the mix: back to full, overlapped, settled and checked again
        zox_tst_lsb_swap(world, 5);
        zox_tst_lsb_stage = 5;
        zox_tst_lsb_frames = 0;
        zox_tst_lsb_settled = 0;
        return 0;
    }
    if (zox_tst_lsb_stage == 5) {
        return 1;
    }
    zox_tst_lsb_step++;
    if (zox_tst_lsb_step >= zox_tst_lsb_steps) {
        zox_tst_lsb_stage = 3;
        zox_tst_lsb_frames = 0;
        return 0;
    }
    zox_tst_lsb_swap(world, zox_tst_lsb_step);
    zox_tst_lsb_frames = 0;
    zox_tst_lsb_settled = 0;
    return 0;
}

void zox_tst_lod_swap_borders_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_lsb_checked >= zox_tst_lsb_checks, "it stopped at check [%i] of [%i] (stage [%i])", zox_tst_lsb_checked,
        zox_tst_lsb_checks, zox_tst_lsb_stage);
    // the checks it made: overlapping first skips the settled steps but the first
    for (int s = zox_tst_lsb_overlap_first ? zox_tst_lsb_steps - 1 : 0; s < zox_tst_lsb_checked && s < zox_tst_lsb_checks; s++) {
        zox_log("[tst] [metric] lod_swap_borders check [%i]%s: [%i] borders compared, [%i] seams, [%i] chunks not ready", s,
            s == zox_tst_lsb_steps ? " (overlapped, on a mix)" : s == zox_tst_lsb_steps + 1 ? " (overlapped, back to full)" : "",
            zox_tst_lsb_pairs[s], zox_tst_lsb_missing[s], zox_tst_lsb_unready[s]);
        zox_tst_check(zox_tst_lsb_pairs[s] > 0, "step [%i] compared no borders", s);
        zox_tst_check(!zox_tst_lsb_missing[s], "step [%i]: [%i] border cells owed a face drawn without one (seams)", s,
            zox_tst_lsb_missing[s]);
        zox_tst_check(!zox_tst_lsb_unready[s], "step [%i]: [%i] chunks not ready once settled", s, zox_tst_lsb_unready[s]);
    }
    zox_log("[tst] [metric] lod_swap_borders [%i] swaps seen, [%i] holes, [%i] dark", zox_tst_lsb_swaps, zox_tst_lsb_holes,
        zox_tst_lsb_dark);
    zox_tst_check(zox_tst_lsb_swaps > 0, "no lod swaps seen, nothing was tested");
    zox_tst_check(!zox_tst_lsb_holes, "[%i] frames a chunk drew nothing after drawing (holes)", zox_tst_lsb_holes);
    zox_tst_check(!zox_tst_lsb_dark, "[%i] swaps drew a mesh whose lights never built (dark)", zox_tst_lsb_dark);
}
