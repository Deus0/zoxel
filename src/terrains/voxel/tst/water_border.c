// tst: water_border, water across chunk borders draws only its surface: no faces between two chunks' water (they're
//  seen through it), and no hidden faces between chunks' solids, each set exactly
//  - a chunk3 parent of its own (lights/tst/chunk3_parent.c: a realm, 3 x 3 x 3 lit air chunks, one depth, no terrain)
//  - a pool across 18 chunks (x and z -8 to 23, its borders at 0 and 16 both ways): water sources two deep, y 15 and
//    16 (across the chunk rows' border at 16), a brick floor under (y 14) and a brick rim round it, open to the sky
//  - meshed as the build meshes (vulkan gpu, gl cpu), read from what's drawn (light_helpers.c zox_tst_chunk_mesh_faces):
//    water's faces are its top only, 32 x 32 = 1024 cells of it, none upright or under
//  - its borders (seams.c, every border of the 27): none owed and missing, no water faces between water, no hidden
//    faces at all (the chunks are at one depth), and the pool's 33 water borders seen (12 a row, 9 between rows)
//  - play test 2026-11-28: water drew faces between chunks (vulkan, gpu meshing); a streamed world had no water on its
//    borders to test
//  - run: bash bsh/tst.sh water_border (--vulkan for gpu meshing)
#define zox_tst_wborder_low -8
#define zox_tst_wborder_high 23
#define zox_tst_wborder_y 15     // its water two deep, 15 and 16: across the border between chunk rows 0 and 1
byte zox_tst_wborder_stage = 0;
int zox_tst_wborder_frames = 0;

// a block set at a position round the origin (chunks -1 to 1), as an edit (its chunk's VoxelNodeQueue)
static inline void zox_tst_wborder_set(ecs* world, int3 p, byte value) {
    const int side = octree_size(terrain_depth);
    const int3 c = { (int) floorf((float) p.x / side), (int) floorf((float) p.y / side), (int) floorf((float) p.z / side) };
    const entity chunk = zox_tst_chunk_at(world, c);
    if (!zox_valid(chunk)) {
        return;
    }
    const byte3 local = { p.x - c.x * side, p.y - c.y * side, p.z - c.z * side };
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value, .position = local });
}

byte zox_tst_water_border_ready(ecs* world) {
    zox_tst_wborder_frames++;
    zox_tst_progress(zox_tst_wborder_stage * 1000 + zox_tst_wborder_frames);
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    if (zox_tst_wborder_stage == 0) {
        const byte water = zox_tst_chunks_block(world, zox_block_material_liquid, 0);
        const byte bricks = zox_getv(zox_get_child_by_id(world, zox_tst_chunks_realm, zox_id(BlockBricks)), BlockIndex);
        zox_tst_check(water && bricks, "the realm has no water [%i] or bricks [%i]", water, bricks);
        if (!water || !bricks) {
            return 1;
        }
        const int low = zox_tst_wborder_low - 1, high = zox_tst_wborder_high + 1, y = zox_tst_wborder_y;
        for (int x = low; x <= high; x++) for (int z = low; z <= high; z++) {
            zox_tst_wborder_set(world, (int3) { x, y - 1, z }, bricks);
            const byte rim = x == low || x == high || z == low || z == high;
            for (int h = 0; h < 2; h++) {
                zox_tst_wborder_set(world, (int3) { x, y + h, z }, rim ? bricks : water);
            }
        }
        zox_tst_wborder_stage = 1;
        zox_tst_wborder_frames = 0;
        return 0;
    }
    // edited, meshed and lit (the parent ready again), a few frames more
    zox_tst_waiting = "the pool built and meshed";
    return zox_tst_wborder_frames > 10;
}

// water's faces' area by which way they face: up and down (flat) or upright
typedef struct {
    float flat;
    float upright;
    int faces;
} zox_tst_wborder_water;

static void zox_tst_wborder_face(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) world;
    (void) terrain;
    if (!face->liquid) {
        return;
    }
    zox_tst_wborder_water* water = data;
    const float3* c = face->corners;
    const float3 u = float3_sub(c[1], c[0]), v = float3_sub(c[3], c[0]);
    const float area = float3_length(float3_cross(u, v));
    const byte flat = c[0].y == c[1].y && c[0].y == c[2].y && c[0].y == c[3].y;
    if (flat) {
        water->flat += area;
    } else {
        water->upright += area;
    }
    water->faces++;
}

void zox_tst_water_border_check(ecs* world) {
    const entity parent = zox_tst_chunks_parent;
    // what water draws, in the nine chunks it's in
    zox_tst_wborder_water water = { 0 };
    for (int x = -1; x <= 1; x++) for (int y = 0; y <= 1; y++) for (int z = -1; z <= 1; z++) {
        zox_tst_chunk_mesh_faces(world, parent, zox_tst_chunk_at(world, (int3) { x, y, z }), zox_tst_wborder_face, &water);
    }
    const int side = zox_tst_wborder_high - zox_tst_wborder_low + 1;
    zox_log("[tst] [metric] water_border [%s meshing]: water [%i] faces, flat [%.0f] (its top [%i]), upright [%.0f]",
        zox_chunks3_gpu_meshing ? "gpu" : "cpu", water.faces, water.flat, side * side, water.upright);
    zox_tst_check(water.faces, "the pool's water drew nothing");
    zox_tst_check(fabsf(water.upright) < 0.5f, "water drew [%.0f] upright faces: between its chunks, or against its rim",
        water.upright);
    zox_tst_check(fabsf(water.flat - side * side) < 0.5f, "water drew [%.0f] flat faces, not its top's [%i]", water.flat,
        side * side);
    // every border of the 27 chunks
    zox_tst_seam_reset();
    zox_tst_seam_result result = { 0 };
    zox_tst_seam_check(world, parent, 0, &result);
    zox_log("[tst] [metric] water_border: [%i] borders ([%i] with water both sides), [%i] seams, [%i] hidden faces drawn "
        "([%i] water, [%i] between lods), [%i] not ready", result.pairs, result.liquid_pairs, result.missing, result.extra,
        result.extra_liquid, result.extra_lod, result.unready);
    zox_tst_check(result.liquid_pairs >= 33, "only [%i] borders with water both sides, not the pool's 33", result.liquid_pairs);
    zox_tst_check(!result.missing, "[%i] border cells owed a face drawn without one", result.missing);
    zox_tst_check(!result.extra_liquid, "[%i] water faces drawn between chunks' water", result.extra_liquid);
    zox_tst_check(!result.extra, "[%i] hidden faces drawn between chunks (all at one depth)", result.extra);
}
