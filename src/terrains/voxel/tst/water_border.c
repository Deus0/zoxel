// tst: water_border and its cases, water across chunk borders draws only what's seen, each set exactly: no faces
//  between two chunks' water (they're seen through it), no hidden faces between chunks' solids
//  - a chunk3 parent of its own (lights/tst/chunk3_parent.c: a realm, 3 x 3 x 3 lit air chunks round the origin, no
//    terrain: water doesn't flow there, levels stay as set)
//  - a pool across the chunks (x and z -8 to 23, borders at 0 and 16 both ways), a brick floor under and a brick rim
//    round it, open to the sky; edits through each chunk's VoxelNodeQueue (at its depth)
//  - read from what's drawn (light_helpers.c zox_tst_chunk_mesh_faces, gpu or cpu, coarse lods scaled): water's flat
//    faces' area (its top), its upright faces' area, each exact; and every border (seams.c): none owed and missing,
//    no water faces between water, no hidden faces at all (between lods too: the layouts line up with their cells)
//  - cases, a test each:
//    - water_border: sources two deep (y 15 and 16) across the rows' border too: its top 32 x 32 flat, none upright
//    - water_border_lod: the x 1 chunks drawn a depth coarser (2 x 2 x 2 blocks a voxel), the pool laid out on their
//      cells (y 14 and 15, rim 2 thick): the same
//    - water_border_flow: sources at x under 16, flowing water (level 4, half a block) from 16, the border: its tops
//      flat (1024), and upright only the sources' half faces over the flowing (32 x 0.5)
//    - water_border_late: the pool runs past the 27 chunks (to x 39), the chunks there (x 2) spawned once the rest
//      meshed, their part generated into their voxels (no edit, as streaming's generation): walls drawn toward them
//      then must go (48 x 32 flat)
//  - play test 2026-11-28: water drew faces between chunks (vulkan, gpu meshing)
//  - run: bash bsh/tst.sh water_border (_lod, _flow, _late; --vulkan for gpu meshing)
enum { zox_tst_wb_same, zox_tst_wb_lod, zox_tst_wb_flow, zox_tst_wb_late };
byte zox_tst_wb_case = zox_tst_wb_same;
byte zox_tst_wborder_stage = 0;
int zox_tst_wborder_frames = 0;
#define zox_tst_wb_low -8
#define zox_tst_wb_high 23
#define zox_tst_wb_late_high 39

// generated: blocks written straight into chunks' voxels, as generation does (no edit: nothing told), else edits
byte zox_tst_wborder_generated = 0;

// a block set at a terrain position at its chunk's depth (a lower detail chunk's voxel holds 2 x 2 x 2 blocks): an edit
//  (its VoxelNodeQueue), or generated (zox_tst_wborder_generated: set_clean_VoxelNode, as a chunk's generation)
static inline void zox_tst_wborder_set(ecs* world, int3 p, byte value) {
    const int side = octree_size(terrain_depth);
    const int3 c = { (int) floorf((float) p.x / side), (int) floorf((float) p.y / side), (int) floorf((float) p.z / side) };
    const entity chunk = zox_tst_chunk_at(world, c);
    if (!zox_valid(chunk)) {
        return;
    }
    const byte depth = zox_getv(chunk, NodeDepth);
    const int scale = 1 << (terrain_depth - depth);
    const byte3 local = { (p.x - c.x * side) / scale, (p.y - c.y * side) / scale, (p.z - c.z * side) / scale };
    if (zox_tst_wborder_generated) {
        spinlock* lock = zox_octree_lock(world, chunk);
        zox_octree_lock_begin(lock);
        set_clean_VoxelNode(zox_getm(chunk, VoxelNode), depth, local, value);
        zox_octree_lock_end(lock);
        return;
    }
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value, .position = local });
}

// a liquid block by its water level (a source 8, flowing 7 to 1), 0 if none
static inline byte zox_tst_wborder_water(ecs* world, byte level) {
    const BlockLinks* blocks = zox_get(zox_tst_chunks_realm, BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        const entity b = blocks->value[i];
        if (zox_valid(b) && zox_has(b, BlockMaterial) && zox_getv(b, BlockMaterial) == zox_block_material_liquid &&
            zox_has(b, BlockWaterLevel) && zox_getv(b, BlockWaterLevel) == level && !zox_has(b, BlockVox)) {
            return zox_getv(b, BlockIndex);
        }
    }
    return 0;
}

// the pool from x low to high (z low to 23), its water rows y to y + depth - 1, a rim thick round it, a floor under
static inline void zox_tst_wborder_pool(ecs* world, int x_low, int x_high, int y, int depth, int thick, byte bricks,
    byte source, byte flowing)
{
    for (int x = x_low - thick; x <= x_high + thick; x++) for (int z = zox_tst_wb_low - thick; z <= zox_tst_wb_high + thick; z++) {
        for (int f = 1; f <= thick; f++) {
            zox_tst_wborder_set(world, (int3) { x, y - f, z }, bricks);
        }
        const byte rim = x < x_low || x > x_high || z < zox_tst_wb_low || z > zox_tst_wb_high;
        const byte water = flowing && x >= 16 ? flowing : source;
        for (int h = 0; h < depth; h++) {
            zox_tst_wborder_set(world, (int3) { x, y + h, z }, rim ? bricks : water);
        }
    }
}

byte zox_tst_water_border_ready(ecs* world) {
    zox_tst_wborder_frames++;
    zox_tst_progress(zox_tst_wborder_stage * 1000 + zox_tst_wborder_frames);
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    const byte source = zox_tst_wborder_water(world, zox_water_level_source);
    const byte flowing = zox_tst_wborder_water(world, 4);
    const byte bricks = zox_getv(zox_get_child_by_id(world, zox_tst_chunks_realm, zox_id(BlockBricks)), BlockIndex);
    if (zox_tst_wborder_stage == 0) {
        zox_tst_check(source && bricks && (zox_tst_wb_case != zox_tst_wb_flow || flowing),
            "the realm has no water source [%i], bricks [%i] or flowing water at level 4 [%i]", source, bricks, flowing);
        if (!source || !bricks || (zox_tst_wb_case == zox_tst_wb_flow && !flowing)) {
            return 1;
        }
        if (zox_tst_wb_case == zox_tst_wb_lod) {
            zox_tst_wborder_pool(world, zox_tst_wb_low, zox_tst_wb_high, 14, 2, 2, bricks, source, 0);
        } else if (zox_tst_wb_case == zox_tst_wb_flow) {
            zox_tst_wborder_pool(world, zox_tst_wb_low, zox_tst_wb_high, 4, 1, 1, bricks, source, flowing);
        } else {
            const int high = zox_tst_wb_case == zox_tst_wb_late ? zox_tst_wb_late_high : zox_tst_wb_high;
            zox_tst_wborder_pool(world, zox_tst_wb_low, high, 15, 2, 1, bricks, source, 0);
        }
        zox_tst_wborder_stage = 1;
        zox_tst_wborder_frames = 0;
        return 0;
    }
    if (zox_tst_wborder_frames < 10) {
        return 0;
    }
    // late: the chunks past the pool's end (x 2) come now, as streaming brings them: their part of the pool generated
    //  into their voxels (no edit), then lit, as a generated chunk is
    if (zox_tst_wb_case == zox_tst_wb_late && zox_tst_wborder_stage == 1) {
        entity late[9];
        for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
            const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_chunks_parent, (int3) { 2, y, z },
                terrain_depth);
            if (y == 1) {
                zox_add(chunk, SunnyChunk);
            } else if (y == -1) {
                zox_add(chunk, BottomChunk);
            }
            late[(y + 1) * 3 + z + 1] = chunk;
        }
        zox_tst_wborder_generated = 1;
        for (int x = 32; x <= zox_tst_wb_late_high + 1; x++) for (int z = zox_tst_wb_low - 1; z <= zox_tst_wb_high + 1; z++) {
            zox_tst_wborder_set(world, (int3) { x, 14, z }, bricks);
            const byte rim = x > zox_tst_wb_late_high || z < zox_tst_wb_low || z > zox_tst_wb_high;
            for (int h = 0; h < 2; h++) {
                zox_tst_wborder_set(world, (int3) { x, 15 + h, z }, rim ? bricks : source);
            }
        }
        zox_tst_wborder_generated = 0;
        for (byte i = 0; i < 9; i++) {
            zox_setv(late[i], GenerateChunk, zox_generate_terrain_sunlight);
        }
        zox_tst_wborder_stage = 3;
        zox_tst_wborder_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the pool built and meshed";
    return 1;
}

// water's faces' area by which way they face: up and down (flat) or upright
typedef struct {
    float flat;
    float upright;
    int faces;
} zox_tst_wborder_area;

static void zox_tst_wborder_face(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) world;
    (void) terrain;
    if (!face->liquid) {
        return;
    }
    zox_tst_wborder_area* area = data;
    const float3* c = face->corners;
    const float a = float3_length(float3_cross(float3_sub(c[1], c[0]), float3_sub(c[3], c[0])));
    if (c[0].y == c[1].y && c[0].y == c[2].y && c[0].y == c[3].y) {
        area->flat += a;
    } else {
        area->upright += a;
    }
    area->faces++;
}

void zox_tst_water_border_check(ecs* world) {
    const char* names[] = { "water_border", "water_border_lod", "water_border_flow", "water_border_late" };
    const char* name = names[zox_tst_wb_case];
    const entity parent = zox_tst_chunks_parent;
    // what water draws, in every chunk the pool's in (x -1 to 2, the late case's x 2)
    zox_tst_wborder_area water = { 0 };
    for (int x = -1; x <= 2; x++) for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
        const entity chunk = zox_tst_chunk_at(world, (int3) { x, y, z });
        if (zox_valid(chunk)) {
            zox_tst_chunk_mesh_faces(world, parent, chunk, zox_tst_wborder_face, &water);
        }
    }
    const int width = (zox_tst_wb_case == zox_tst_wb_late ? zox_tst_wb_late_high : zox_tst_wb_high) - zox_tst_wb_low + 1;
    const float flat = width * (zox_tst_wb_high - zox_tst_wb_low + 1);
    const float upright = zox_tst_wb_case == zox_tst_wb_flow ? (zox_tst_wb_high - zox_tst_wb_low + 1) * 0.5f : 0;
    zox_log("[tst] [metric] %s [%s meshing]: water [%i] faces, flat [%.1f] (expected [%.1f]), upright [%.1f] (expected "
        "[%.1f])", name, zox_chunks3_gpu_meshing ? "gpu" : "cpu", water.faces, water.flat, flat, water.upright, upright);
    zox_tst_check(water.faces, "the pool's water drew nothing");
    zox_tst_check(fabsf(water.flat - flat) < 0.01f, "water drew [%.1f] flat faces, not its top's [%.1f]", water.flat, flat);
    zox_tst_check(fabsf(water.upright - upright) < 0.01f, "water drew [%.1f] upright faces, not [%.1f]: between its "
        "chunks, or against its rim", water.upright, upright);
    // every border
    zox_tst_seam_reset();
    zox_tst_seam_result result = { 0 };
    zox_tst_seam_check(world, parent, 0, &result);
    zox_log("[tst] [metric] %s: [%i] borders ([%i] between lods, [%i] with water both sides), [%i] seams, [%i] hidden "
        "faces drawn ([%i] water, [%i] between lods), [%i] not ready", name, result.pairs, result.lod_pairs,
        result.liquid_pairs, result.missing, result.extra, result.extra_liquid, result.extra_lod, result.unready);
    zox_tst_check(!result.unready, "[%i] borders beside chunks not ready", result.unready);
    zox_tst_check(result.liquid_pairs >= (zox_tst_wb_case == zox_tst_wb_late ? 45 : 12),
        "only [%i] borders with water both sides", result.liquid_pairs);
    zox_tst_check(zox_tst_wb_case != zox_tst_wb_lod || result.lod_pairs, "no borders between lods, the lod wasn't tested");
    zox_tst_check(!result.missing, "[%i] border cells owed a face drawn without one", result.missing);
    // flowing water beside a source: the seams' rule (water hides water) doesn't know levels, its half faces are seen
    if (zox_tst_wb_case != zox_tst_wb_flow) {
        zox_tst_check(!result.extra_liquid, "[%i] water faces drawn between chunks' water", result.extra_liquid);
        zox_tst_check(!result.extra, "[%i] hidden faces drawn between chunks", result.extra);
    } else {
        zox_tst_check(result.extra == result.extra_liquid, "[%i] hidden solid faces drawn between chunks",
            result.extra - result.extra_liquid);
    }
}

// the x 1 chunks a depth coarser (water_border_lod)
static byte zox_tst_wb_lod_depth(int3 position) {
    return position.x == 1 ? terrain_depth - 1 : terrain_depth;
}

static void zox_tst_wb_lod_setup() {
    zox_tst_wb_case = zox_tst_wb_lod;
    zox_tst_chunks_depth = zox_tst_wb_lod_depth;
    zox_tst_chunks_y_min = 0;
}

static void zox_tst_wb_flow_setup() {
    zox_tst_wb_case = zox_tst_wb_flow;
}

static void zox_tst_wb_late_setup() {
    zox_tst_wb_case = zox_tst_wb_late;
}

void zox_tsts_water_border(ecs* world) {
    (void) world;
    zox_tst_add("water_border", zox_tst_water_border_ready, zox_tst_water_border_check, 90);
    zox_tst_set_setup("water_border", NULL, 1);
    zox_tst_add("water_border_lod", zox_tst_water_border_ready, zox_tst_water_border_check, 90);
    zox_tst_set_setup("water_border_lod", zox_tst_wb_lod_setup, 1);
    zox_tst_add("water_border_flow", zox_tst_water_border_ready, zox_tst_water_border_check, 90);
    zox_tst_set_setup("water_border_flow", zox_tst_wb_flow_setup, 1);
    zox_tst_add("water_border_late", zox_tst_water_border_ready, zox_tst_water_border_check, 90);
    zox_tst_set_setup("water_border_late", zox_tst_wb_late_setup, 1);
}
