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
//  - lod_light_flash: generated coarse, then as a stream moves: adjacent refinements, a column unloaded
//    (chunk3_unload) and one spawned past the other side (generated coarse), coarsening, each a frame or a few apart;
//    settled its borders watertight. Through the script, no face 40 lighter than it was drawn at, first or since (drawn
//    dark then lit, or dark a while and back: its darkest corner), read from what's drawn (light_helpers.c, the gpu's
//    read back, or cpu arrays once uploaded). Unless a chunk round it (its 26, not its own) drew differently since it
//    was drawn: the world round it changed, its light with it (a coarser neighbour draws coarse solids at the border,
//    its corners shaded by them, finer they're lit as it is; or light comes in where it opened), a frame or more after
//    as its sides rebuild and relight. Lit with nothing round it changed since is a flash, as is one whose mesh was
//    shown while the lights round it settled (TestMeshShownSettling, recorded by chunk_mesh_show at publication).
//  - its cause too: no shown mesh baked while those lights settled, no settled chunk dark under sunlit air, and a direct
//    chunk_mesh_ready check that a ready lod cannot swap while only its neighbour relights. Each action must change
//    chunks, and faces must be read from all three final columns (no arbitrary total face count).
//  - run: bash bsh/tst.sh lod_swap_borders (lod_refine_borders, lod_refine_overlap, lod_light_flash; --vulkan for
//    gpu meshing)
#define zox_tst_lsb_steps 6
#define zox_tst_lsb_chunks 27
byte zox_tst_lsb_stage = 0;
byte zox_tst_lsb_refine = 0;            // generated coarse, refined: voxels generated again finer
byte zox_tst_lsb_overlap_first = 0;     // straight to the overlapping swaps
byte zox_tst_lsb_solid = 0;             // the solid block it fills with
byte zox_tst_lsb_stream = 0;            // lod_light_flash: its stream script after the first settle
#define zox_tst_lsb_actions 6
static const int zox_tst_lsb_action_frames[zox_tst_lsb_actions] = { 2, 1, 3, 1, 2, 5 };
int zox_tst_lsb_action = 0, zox_tst_lsb_dips = 0;
int zox_tst_lsb_action_counts[zox_tst_lsb_actions];
int zox_tst_lsb_column_faces[3];
uint zox_tst_lsb_baked_start = 0;
int zox_tst_lsb_unlit = 0;
byte zox_tst_lsb_wait_checked = 0;
// faces drawn through the stream script, by where they are: the light each was first drawn at and is now, and whether
//  whether it rose 40 with no lod changing round it
#define zox_tst_lsb_faces 65536    // a power of two, over twice the faces drawn
typedef struct {
    uint64_t key;       // 0 empty: its centre (full detail cells, twice), its mesh's depth, its chunk
    byte first;         // its darkest corner's sky light when first drawn
    byte least;         // ... its darkest since
    byte last;          // ... now
    byte index;         // its chunk's in zox_tst_lsb_chunk
    int since;          // the frame its chunk drew it (read a frame or more on, once uploaded), or it was last lit by a
                        //  lod's change
    byte early;         // its mesh was shown while the lights round it settled, recorded at publication
    byte flashed;       // 40 lighter than its darkest, no lod changing round it
    int3 chunk;
    float3 corner;
} zox_tst_lsb_face;
zox_tst_lsb_face* zox_tst_lsb_face_map = NULL;
// the frame each chunk last drew differently (another mesh, or its mesh's geometry uploaded again), and which are
//  round each (within 1 on each axis: a face's corners read them)
int zox_tst_lsb_frame_count = 0, zox_tst_lsb_relods = 0, zox_tst_lsb_tracked = 0, zox_tst_lsb_flash_details = 0;
int zox_tst_lsb_drawn_frame[zox_tst_lsb_chunks];
uint zox_tst_lsb_drawn_count[zox_tst_lsb_chunks];
byte zox_tst_lsb_round[zox_tst_lsb_chunks][zox_tst_lsb_chunks];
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

void zox_tst_lod_swap_borders_setup() {
    terrain_depth = 3;
}

void zox_tst_lod_refine_borders_setup() {
    terrain_depth = 3;
    zox_tst_lsb_refine = 1;
    zox_tst_chunks_depth = zox_tst_lsb_coarse;
}

void zox_tst_lod_light_flash_setup() {
    zox_tst_lod_refine_borders_setup();
    terrain_depth = 4;
    zox_tst_lsb_stream = 1;
    zox_chunks3_gpu_meshing = 1;
    zox_tst_lsb_baked_start = zox_chunk_gpu_meshes_baked_dark;
}

// a drawn face kept by where it is (its chunk, its centre and its mesh's depth): first light, then its light each
//  frame after
static void zox_tst_lsb_face_seen(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) terrain;
    const byte depth = ((const byte*) data)[0], chunk = ((const byte*) data)[1];
    float3 c = float3_zero;
    for (byte k = 0; k < 4; k++) {
        c = float3_add(c, face->corners[k]);
    }
    // its centre in half cells, from its chunk's origin: unique to a face at a depth (corners sum to 4 x centre)
    const int x = (int) roundf(c.x / 2) + face->origin.x * 2 + 4096, y = (int) roundf(c.y / 2) + face->origin.y * 2 + 4096,
        z = (int) roundf(c.z / 2) + face->origin.z * 2 + 4096;
    // and its chunk: two chunks' faces on the plane between them (one open into the other) were one. 64 bits, not
    //  ulong (32 on windows: z and the depth were lost, faces a column apart were one)
    const uint64_t key = 1 + (((uint64_t) x & 0xffff) | (((uint64_t) y & 0xffff) << 16) | (((uint64_t) z & 0xffff) << 32) |
        ((uint64_t) depth << 48) | ((uint64_t) chunk << 56));
    uint index = (uint) ((key * 0x9e3779b97f4a7c15ULL) >> 48) & (zox_tst_lsb_faces - 1);
    for (int probes = 0; probes < zox_tst_lsb_faces; probes++) {
        zox_tst_lsb_face* slot = &zox_tst_lsb_face_map[index];
        if (!slot->key) {
            slot->key = key;
            slot->first = slot->least = slot->last = face->sky_least;
            slot->corner = float3_add(face->corners[0], int3_to_float3(face->origin));
            slot->chunk = zox_getv(face->chunk, ChunkPosition);
            slot->index = chunk;
            slot->since = zox_tst_lsb_drawn_frame[chunk];
            const entity mesh = zox_tst_ls_drawn(world, face->chunk);
            slot->early = mesh && zox_has(mesh, TestMeshShownSettling) && zox_getv(mesh, TestMeshShownSettling);
            zox_tst_lsb_tracked++;
            if (slot->chunk.x >= 0 && slot->chunk.x <= 2) {
                zox_tst_lsb_column_faces[slot->chunk.x]++;
            }
            return;
        }
        if (slot->key == key) {
            slot->last = face->sky_least;
            slot->least = slot->last < slot->least ? slot->last : slot->least;
            if (slot->last >= slot->least + 40 && !slot->flashed) {
                byte relod = 0;
                for (int j = 0; j < zox_tst_lsb_chunks && !slot->early; j++) {
                    relod |= j != chunk && zox_tst_lsb_round[chunk][j] && zox_tst_lsb_drawn_frame[j] >= slot->since;
                }
                slot->flashed = !relod;
                if (slot->flashed && zox_tst_lsb_flash_details < 6) {
                    const entity mesh = zox_tst_ls_drawn(world, face->chunk);
                    zox_log("[tst] lod_light_flash: detail early [%i] since [%i] at [%i] lod [%i] drawn [%i] mesh d[%i] "
                        "held [%i] build [%i] relight [%i] upload [%i] fence [%i]", slot->early, slot->since,
                        zox_tst_lsb_frame_count, zox_getv(face->chunk, ChunkLodDirty), zox_tst_lsb_drawn_frame[chunk],
                        mesh ? zox_getv(mesh, RenderDepth) : -1, mesh && zox_has(mesh, BuildDisabled),
                        mesh && zox_has(mesh, BuildMesh), mesh && zox_has(mesh, BuildMeshColors),
                        mesh && zox_has(mesh, MeshDirty), mesh && zox_getv(mesh, MeshFence));
                    zox_tst_lsb_flash_details++;
                }
                // the lod's change: lit from here on, watched again from it
                if (relod) {
                    slot->least = slot->last;
                    slot->since = zox_tst_lsb_frame_count;
                    zox_tst_lsb_relods++;
                }
            }
            return;
        }
        index = (index + 1) & (zox_tst_lsb_faces - 1);
    }
}

// every chunk's drawn mesh's faces (mid swap the old lod's, its depth not the chunk's yet), as drawn
static inline void zox_tst_lsb_faces_seen(ecs* world) {
    // which chunks are round which (a column unloaded, one spawned in its slots)
    for (int i = 0; i < zox_tst_lsb_chunks; i++) for (int j = 0; j < zox_tst_lsb_chunks; j++) {
        const entity a = zox_tst_lsb_chunk[i], b = zox_tst_lsb_chunk[j];
        const int3 pa = zox_valid(a) ? zox_getv(a, ChunkPosition) : int3_zero, pb = zox_valid(b) ? zox_getv(b, ChunkPosition) : int3_zero;
        zox_tst_lsb_round[i][j] = zox_valid(a) && zox_valid(b) && abs(pa.x - pb.x) <= 1 && abs(pa.y - pb.y) <= 1 &&
            abs(pa.z - pb.z) <= 1;
    }
    for (int i = 0; i < zox_tst_lsb_chunks; i++) {
        const entity chunk = zox_tst_lsb_chunk[i];
        const entity mesh = zox_valid(chunk) ? zox_tst_ls_drawn(world, chunk) : 0;
        // cpu built or relit, not uploaded (or rebuilding against newer voxels): the gpu draws its last buffers,
        //  its arrays aren't what's drawn (new faces at placeholder light, or partially relit stale geometry)
        if (mesh && (zox_has(mesh, GpuMesh) || (!zox_has(mesh, BuildMesh) && !zox_has(mesh, MeshDirty) &&
            !zox_has(mesh, BuildMeshColors) && !zox_has(mesh, MeshColorsDirty)))) {
            byte data[2] = { zox_getv(mesh, RenderDepth), (byte) i };
            zox_tst_mesh_faces(world, zox_tst_chunks_parent, chunk, mesh, zox_tst_lsb_face_seen, data);
        }
    }
}

// a column of chunks to a depth, as streaming swaps them
static inline int zox_tst_lsb_column_depth(ecs* world, int column, byte depth) {
    int changed = 0;
    for (int i = 0; i < zox_tst_lsb_chunks; i++) {
        const entity chunk = zox_tst_lsb_chunk[i];
        if (!zox_valid(chunk) || zox_getv(chunk, ChunkPosition).x != column || zox_getv(chunk, RenderDepth) == depth) {
            continue;
        }
        zox_setv(chunk, RenderDepth, depth);
        chunk_neighbors_rebuild_sides(world, chunk);
        zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_start);
        changed++;
    }
    return changed;
}

// the stream script: refine x 0; refine x 1 and unload x -1 together; spawn x 2 coarse, coarsen x 1 then x 0,
// refine x 2. The first two actions overlap refinements beside each other.
static inline void zox_tst_lsb_stream_action(ecs* world, entity parent, int action) {
    const byte full = terrain_depth;
    int changed = 0;
    if (action == 0) {
        changed = zox_tst_lsb_column_depth(world, 0, full);
    } else if (action == 1 || action == 2) {
        if (action == 1) {
            changed += zox_tst_lsb_column_depth(world, 1, full);
        }
        ChunkLinks* links = zox_get_mut(parent, ChunkLinks);
        for (int i = 0; i < zox_tst_lsb_chunks; i++) {
            const entity chunk = zox_tst_lsb_chunk[i];
            if (!zox_valid(chunk) || zox_getv(chunk, ChunkPosition).x != -1) {
                continue;
            }
            const int3 p = zox_getv(chunk, ChunkPosition);
            if (action == 1) {
                chunk3_unload(world, chunk, links, p, 0);
                zox_tst_lsb_drew[i] = 0;
                zox_tst_lsb_drawn_frame[i] = zox_tst_lsb_frame_count;
                zox_tst_lsb_drawn_count[i] = 0;
                changed++;
            }
        }
        if (action == 2) {
            // the x -1 slots take the new x 2 column (the unloaded ones are gone)
            int n = 0;
            for (int i = 0; i < zox_tst_lsb_chunks; i++) {
                if (zox_valid(zox_tst_lsb_chunk[i])) {
                    continue;
                }
                const int y = n / 3 - 1, z = n % 3 - 1;
                n++;
                const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, parent, (int3) { 2, y, z }, full - 2);
                if (y == 1) {
                    zox_add(chunk, SunnyChunk);
                } else if (y == -1) {
                    zox_add(chunk, BottomChunk);
                }
                zox_tst_lsb_chunk[i] = chunk;
                zox_tst_lsb_drew[i] = 0;
                zox_tst_lsb_drawn_frame[i] = zox_tst_lsb_frame_count;
                zox_tst_lsb_drawn_count[i] = 0;
                zox_tst_lsb_generate(world, chunk, zox_tst_lsb_solid);
                changed++;
            }
        }
    } else if (action == 3) {
        changed = zox_tst_lsb_column_depth(world, 1, full - 1);
    } else if (action == 4) {
        changed = zox_tst_lsb_column_depth(world, 0, full - 1);
    } else {
        changed = zox_tst_lsb_column_depth(world, 2, full);
    }
    zox_tst_lsb_action_counts[action] = changed;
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
        if (!zox_valid(chunk)) {
            zox_tst_lsb_drew[i] = 0;
            continue;
        }
        const entity mesh = zox_tst_ls_drawn(world, chunk);
        const entity last = zox_tst_lsb_drew[i];
        const uint count = mesh && zox_has(mesh, MeshRenderCount) ? zox_getv(mesh, MeshRenderCount) : 0;
        if (mesh != last || count != zox_tst_lsb_drawn_count[i]) {
            zox_tst_lsb_drawn_frame[i] = zox_tst_lsb_frame_count;
            zox_tst_lsb_drawn_count[i] = count;
        }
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

static inline void zox_tst_lsb_light_wait_check(ecs* world) {
    if (zox_tst_lsb_wait_checked) {
        return;
    }
    for (int i = 0; i < zox_tst_lsb_chunks; i++) {
        const entity chunk = zox_tst_lsb_chunk[i];
        const entity mesh = zox_valid(chunk) ? zox_tst_ls_drawn(world, chunk) : 0;
        const entity above = zox_valid(chunk) ? zox_get(chunk, ChunkNeighbors)->value[direction_up] : 0;
        if (!mesh || !zox_valid(above)) {
            continue;
        }
        const byte ready_before = chunk_mesh_ready(world, chunk, mesh, 1);
        const byte dirty = zox_getv(above, LightOctreeDirty);
        zox_setv(above, LightOctreeDirty, 1);
        const byte own_busy = zox_chunk_lighting_busy(world, chunk);
        const byte settling = zox_chunk_lights_settling(world, chunk);
        const byte ready = chunk_mesh_ready(world, chunk, mesh, 1);
        zox_setv(above, LightOctreeDirty, dirty);
        zox_tst_check(ready_before && !own_busy && settling, "the light-wait fixture couldn't isolate a neighbour relighting");
        zox_tst_check(!ready, "an lod swap is ready while a neighbouring chunk relights");
        zox_tst_lsb_wait_checked = 1;
        return;
    }
    zox_tst_check(0, "no settled mesh and neighbour for the light-wait check");
}

byte zox_tst_lod_swap_borders_ready(ecs* world) {
    zox_tst_lsb_frames++;
    zox_tst_lsb_frame_count++;
    zox_tst_progress(zox_tst_lsb_stage * 100000 + zox_tst_lsb_checked * 1000 + zox_tst_lsb_quick_index * 10 +
        (zox_tst_chunks_parent ? zox_tst_chunks_busy(world, zox_tst_chunks_parent) : 0));
    if (zox_tst_lsb_stage >= 2) {
        zox_tst_lsb_frame(world);
    }
    // throughout the stream script: each face's light as drawn, including early swaps beside refinements
    if (zox_tst_lsb_stream && zox_tst_lsb_stage >= 6) {
        zox_tst_lsb_faces_seen(world);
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
    // the stream script: each action a set few frames after the last, then settled and checked
    if (zox_tst_lsb_stage == 6) {
        zox_tst_waiting = "the stream script";
        if (zox_tst_lsb_frames < zox_tst_lsb_action_frames[zox_tst_lsb_action]) {
            return 0;
        }
        zox_tst_lsb_stream_action(world, zox_tst_chunks_parent, zox_tst_lsb_action);
        zox_tst_lsb_action++;
        zox_tst_lsb_frames = 0;
        if (zox_tst_lsb_action >= zox_tst_lsb_actions) {
            zox_tst_lsb_stage = 7;
            zox_tst_lsb_settled = 0;
        }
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
    if (zox_tst_lsb_stream) {
        zox_tst_lsb_light_wait_check(world);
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
    if (zox_tst_lsb_stream) {
        for (int i = 0; i < zox_tst_lsb_chunks; i++) {
            const entity chunk = zox_tst_lsb_chunk[i];
            if (zox_valid(chunk) && zox_tst_unlit_under_sun(world, chunk)) {
                const int3 at = zox_getv(chunk, ChunkPosition);
                zox_tst_lsb_unlit++;
                zox_log("[tst] lod_light_flash: chunk [%i %i %i] settled dark under sunlit air", at.x, at.y, at.z);
            }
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
    if (zox_tst_lsb_stage == 7) {
        // flashes: faces drawn that went 40 lighter, no lod changing round them
        for (int f = 0; f < zox_tst_lsb_faces; f++) {
            const zox_tst_lsb_face* face = &zox_tst_lsb_face_map[f];
            if (face->key && face->flashed) {
                zox_tst_lsb_dips++;
                if (zox_tst_lsb_dips <= 6) {
                    zox_log("[tst] lod_swap_borders: a flash, chunk [%i %i %i] a face at [%.0f %.0f %.0f] drawn at [%i], dark as [%i], lit "
                        "[%i] after", face->chunk.x, face->chunk.y, face->chunk.z, face->corner.x, face->corner.y, face->corner.z,
                        face->first, face->least, face->last);
                }
            }
        }
        return 1;
    }
    if (zox_tst_lsb_stream && zox_tst_lsb_stage == 2) {
        // settled coarse: each chunk's light to compare with, then the stream script
        zox_tst_lsb_face_map = calloc(zox_tst_lsb_faces, sizeof(zox_tst_lsb_face));
        zox_tst_lsb_stage = 6;
        zox_tst_lsb_frames = 0;
        return 0;
    }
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
    const int checks = zox_tst_lsb_stream ? 2 : zox_tst_lsb_checks;
    zox_tst_check(zox_tst_lsb_checked >= checks, "it stopped at check [%i] of [%i] (stage [%i])", zox_tst_lsb_checked,
        checks, zox_tst_lsb_stage);
    if (zox_tst_lsb_stream) {
        zox_log("[tst] [metric] lod_light_flash [%i] faces watched, [%i] 40 lighter as a lod round them changed",
            zox_tst_lsb_tracked, zox_tst_lsb_relods);
        zox_tst_check(zox_tst_lsb_tracked > 0, "no faces were read from what's drawn, no flash was looked for");
        for (int i = 0; i < zox_tst_lsb_actions; i++) {
            zox_tst_check(zox_tst_lsb_action_counts[i] > 0, "stream action [%i] changed no chunks", i);
        }
        for (int i = 0; i < 3; i++) {
            zox_tst_check(zox_tst_lsb_column_faces[i] > 0, "no drawn faces tracked in stream column [%i]", i);
        }
        const uint baked = zox_chunk_gpu_meshes_baked_dark - zox_tst_lsb_baked_start;
        zox_log("[tst] [metric] lod_light_flash [%u] meshes baked while their lights settled, [%i] never lit under sunlight",
            baked, zox_tst_lsb_unlit);
        zox_tst_check(!baked, "[%u] shown meshes baked their lights while the lights round them settled", baked);
        zox_tst_check(!zox_tst_lsb_unlit, "[%i] settled chunks never lit under sunlight", zox_tst_lsb_unlit);
    }
    zox_tst_check(!zox_tst_lsb_dips, "[%i] faces flashed: drawn, then 40 lighter, no lod changing round them", zox_tst_lsb_dips);
    // the checks it made: overlapping first skips the settled steps but the first
    for (int s = zox_tst_lsb_overlap_first ? zox_tst_lsb_steps - 1 : 0; s < zox_tst_lsb_checked && s < zox_tst_lsb_checks; s++) {
        if (zox_tst_lsb_stream && s >= 2) {
            break;
        }
        zox_log("[tst] [metric] lod_swap_borders check [%i]%s: [%i] borders compared, [%i] seams, [%i] chunks not ready", s,
            s == zox_tst_lsb_steps ? " (overlapped, on a mix)" : s == zox_tst_lsb_steps + 1 ? " (overlapped, back to full)" : "",
            zox_tst_lsb_pairs[s], zox_tst_lsb_missing[s], zox_tst_lsb_unready[s]);
        zox_tst_check(zox_tst_lsb_pairs[s] > 0, "step [%i] compared no borders", s);
        zox_tst_check(!zox_tst_lsb_missing[s], "step [%i]: [%i] border cells owed a face drawn without one (seams)", s,
            zox_tst_lsb_missing[s]);
        zox_tst_check(!zox_tst_lsb_unready[s], "step [%i]: [%i] chunks not ready once settled", s, zox_tst_lsb_unready[s]);
    }
    zox_log("[tst] [metric] lod_swap_borders [%i] swaps seen, [%i] holes, [%i] dark, [%i] flashes", zox_tst_lsb_swaps,
        zox_tst_lsb_holes, zox_tst_lsb_dark, zox_tst_lsb_dips);
    zox_tst_check(zox_tst_lsb_swaps > 0, "no lod swaps seen, nothing was tested");
    zox_tst_check(!zox_tst_lsb_holes, "[%i] frames a chunk drew nothing after drawing (holes)", zox_tst_lsb_holes);
    zox_tst_check(!zox_tst_lsb_dark, "[%i] swaps drew a mesh whose lights never built (dark)", zox_tst_lsb_dark);
}
