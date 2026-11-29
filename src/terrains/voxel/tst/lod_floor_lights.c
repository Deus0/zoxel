// tst: lod_floor_lights, a floor under the open sky is lit the same at every lod: coarse chunks don't read stale
//  lights (darklight), nor a chunk beside another lod
//  - data set by hand, no world generation (doc/todo.md, Test Fixes: lod_chunk_lights read a random world's homes):
//    a chunk3 parent of its own (lights/tst/chunk3_parent.c, 3 x 3 x 3 lit air chunks), its x -1 chunks two depths
//    coarser, x 1 one, x 0 full; a solid floor across its top layer (y 1, under the sky) at y 20, open above
//  - once lit and meshed: each top chunk's floor top (its mesh's highest vertices) has the sky's light, every lod
//    near the full one's, none of its vertices dark (beside another lod too: x 0's touch both)
//  - cpu meshing (its setup): its mesh colours are on the cpu to read
//  - run: bash bsh/tst.sh lod_floor_lights
#define zox_tst_lfl_floor 20
byte zox_tst_lfl_stage = 0;
int zox_tst_lfl_frames = 0;

static byte zox_tst_lfl_depth(int3 position) {
    return position.x == -1 ? terrain_depth - 2 : (position.x == 1 ? terrain_depth - 1 : terrain_depth);
}

void zox_tst_lod_floor_lights_setup() {
    zox_tst_chunks_depth = zox_tst_lfl_depth;
    zox_chunks3_gpu_meshing = 0;
}

// a block set at a world voxel position, in the chunk holding it at that chunk's depth (as tst water_border)
static inline void zox_tst_lfl_set(ecs* world, int3 p, byte value) {
    const int side = octree_size(terrain_depth);
    const int3 c = { (int) floorf((float) p.x / side), (int) floorf((float) p.y / side), (int) floorf((float) p.z / side) };
    const entity chunk = zox_tst_chunk_at(world, c);
    if (!zox_valid(chunk)) {
        return;
    }
    const int scale = 1 << (terrain_depth - zox_getv(chunk, NodeDepth));
    const byte3 local = { (p.x - c.x * side) / scale, (p.y - c.y * side) / scale, (p.z - c.z * side) / scale };
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value, .position = local });
}

// a chunk's floor top: its meshes' highest vertices' lights (the r of a vertex's colour), their least and average
static inline int zox_tst_lfl_top(ecs* world, entity chunk, int* least, float* average) {
    entity meshes[zox_chunk_meshes_max];
    const uint length = get_chunk_meshes(world, chunk, meshes);
    float top = -1e9f;
    for (uint pass = 0; pass < 2; pass++) {
        double total = 0;
        int count = 0;
        *least = 255;
        for (uint j = 0; j < length; j++) {
            const entity mesh = meshes[j];
            if (zox_has(mesh, Disabled) || !zox_has(mesh, ChunkMesh) || !zox_has(mesh, MeshColors) ||
                !zox_has(mesh, MeshVertices)) {
                continue;
            }
            const MeshVertices* vertices = zox_get(mesh, MeshVertices);
            const MeshColors* colors = zox_get(mesh, MeshColors);
            for (int k = 0; k < vertices->length && k < colors->length; k++) {
                if (pass == 0) {
                    top = float_max(top, vertices->value[k].y);
                } else if (vertices->value[k].y >= top - 0.0001f) {
                    total += colors->value[k].r;
                    *least = int_min(*least, colors->value[k].r);
                    count++;
                }
            }
        }
        if (pass == 1) {
            *average = count ? (float) (total / count) : 0;
            return count;
        }
    }
    return 0;
}

byte zox_tst_lod_floor_lights_ready(ecs* world) {
    zox_tst_lfl_frames++;
    zox_tst_progress(zox_tst_lfl_stage * 1000 + int_min(zox_tst_lfl_frames, 999));
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    if (zox_tst_lfl_stage == 0) {
        const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        zox_tst_check(solid, "the realm has no solid block");
        if (!solid) {
            return 1;
        }
        const int side = octree_size(terrain_depth);
        for (int x = -side; x < 2 * side; x++) for (int z = -side; z < 2 * side; z++) {
            zox_tst_lfl_set(world, (int3) { x, zox_tst_lfl_floor, z }, solid);
        }
        zox_tst_lfl_stage = 1;
        zox_tst_lfl_frames = 0;
        return 0;
    }
    // the edits queued and applied, then lit and meshed (the fixture busy again till then)
    zox_tst_waiting = "the floor lit and meshed";
    return zox_tst_lfl_frames > 10;
}

void zox_tst_lod_floor_lights_check(ecs* world) {
    float averages[3] = { 0 };
    int leasts[3] = { 255, 255, 255 }, counts[3] = { 0 };
    for (int x = -1; x <= 1; x++) for (int z = -1; z <= 1; z++) {
        const entity chunk = zox_tst_chunk_at(world, (int3) { x, 1, z });
        int least = 0;
        float average = 0;
        const int count = zox_valid(chunk) ? zox_tst_lfl_top(world, chunk, &least, &average) : 0;
        zox_tst_check(count, "chunk [%i 1 %i] drew no floor", x, z);
        if (!count) {
            continue;
        }
        averages[x + 1] += average / 3;
        leasts[x + 1] = int_min(leasts[x + 1], least);
        counts[x + 1] += count;
    }
    const byte depths[3] = { terrain_depth - 2, terrain_depth, terrain_depth - 1 };
    for (int i = 0; i < 3; i++) {
        zox_log("[tst] [metric] lod_floor_lights depth [%i]: floor top light [%.1f], least [%i], [%i] vertices", depths[i],
            averages[i], leasts[i], counts[i]);
        zox_tst_check(leasts[i] > darklight, "depth [%i]'s floor top has dark vertices [%i] under the open sky", depths[i],
            leasts[i]);
        zox_tst_check(averages[i] >= averages[1] * 0.95f, "depth [%i]'s floor top [%.1f] is darker than the full lod's [%.1f]",
            depths[i], averages[i], averages[1]);
    }
}
