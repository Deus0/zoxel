// tst: dig_light, digging a block out of sunlit ground doesn't flash its new faces (the light flickered when a block
//  was destroyed: the rebuilt mesh showed a frame white, unlit, before its light was baked in)
//  - a manual chunk fixture, no player or streaming: a sunlit block, solid on its 4 sides and under it, removed
//  - each frame after (as uploaded: a mesh still building or uploading keeps the last frame's): the faces lining the hole (their middles on its cell's box) in the chunk's meshes (under its
//    materials), their
//    vertex colours' brightness (the light baked in)
//  - from when they all show: no frame more than 15% off the brightness they settle at (a flash); the faces around
//    it (within 4 voxels) stay within their brightness before and after, 15% either way
//  - wait on the rebuilt hole's faces, with a bounded cap for slow meshing; 60 frames can finish before the upload
//  - run: bash bsh/tst.sh dig_light
void zox_tst_dig_light_setup(void) {
    zox_chunks3_gpu_meshing = 0;
}

#define zox_tst_dig_frames 240
byte zox_tst_dig_stage = 0;
int zox_tst_dig_frame = 0;
int zox_tst_dig_first = -1;
entity zox_tst_dig_chunk = 0;
byte3 zox_tst_dig_at;
int zox_tst_dig_faces[zox_tst_dig_frames];
float zox_tst_dig_bright[zox_tst_dig_frames];
float zox_tst_dig_around[zox_tst_dig_frames];
float zox_tst_dig_around_before = 0;
int zox_tst_dig_settled_faces = 0;
float zox_tst_dig_settled_bright = 0;
float zox_tst_dig_settled_around = 0;
float zox_tst_dig_scale = 0;   // a voxel's size, the chunk is at full detail (the terrain's BlockScale)
static const int3 zox_tst_dig_sides[6] = { { 8, 8, 8 }, { 9, 8, 8 }, { 7, 8, 8 }, { 8, 8, 9 }, { 8, 8, 7 }, { 8, 7, 8 } };

// a sunlit surface voxel with solid on 4 sides and under, not at the chunk's edges, 0 if none
static inline byte zox_tst_dig_find(ecs* world, entity chunk, byte3* at) {
    const byte depth = zox_getv(chunk, NodeDepth);
    const int length = octree_size(depth);
    const VoxelNode* voxels = zox_get(chunk, VoxelNode);
    const LightOctree* lights = zox_get(chunk, LightOctree);
    // zox_tst_dig_edge: on the chunk's edge (x 0), its neighbour's faces and light rebuild too
    const byte edge = getenv("zox_tst_dig_edge") != NULL;
    for (int x = edge ? 0 : 2; x < (edge ? 1 : length - 2); x++) for (int z = 2; z < length - 2; z++) for (int y = length - 3; y >= 2; y--) {
        #define zox_tst_dig_v(dx, dy, dz) getv_VoxelNode(voxels, depth, (byte3) { x + dx, y + dy, z + dz })
        if (!zox_tst_dig_v(0, 0, 0) || zox_tst_dig_v(0, 1, 0)) {
            continue;
        }
        if (zox_tst_dig_v(1, 0, 0) && (edge || zox_tst_dig_v(-1, 0, 0)) && zox_tst_dig_v(0, 0, 1) && zox_tst_dig_v(0, 0, -1) &&
            zox_tst_dig_v(0, -1, 0) && getv_LightOctree(lights, depth, (byte3) { x, y + 1, z }) == sunlight)
        {
            *at = (byte3) { x, y, z };
            return 1;
        }
        #undef zox_tst_dig_v
        break;  // the column's surface wasn't one
    }
    return 0;
}

typedef struct {
    byte3 at;
    float scale;
    float3 low, high, middle;
    int faces, around_faces;
    double sum, around_sum;
} zox_tst_dig_samples;

static void zox_tst_dig_sample_face(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) world; (void) terrain;
    zox_tst_dig_samples* samples = data;
    float3 middle = float3_zero;
    float brightness = 0;
    for (byte k = 0; k < 4; k++) {
        middle = float3_add(middle, face->corners[k]);
        const float light = face->sky > face->block ? face->sky : face->block;
        brightness += light;
    }
    middle = float3_scale(middle, 0.25f);
    if (float3_distance(middle, samples->middle) <= 4 * samples->scale) {
        samples->around_faces++;
        samples->around_sum += brightness;
    }
    const float e = samples->scale * 0.01f;
    if (middle.x < samples->low.x - e || middle.y < samples->low.y - e || middle.z < samples->low.z - e ||
        middle.x > samples->high.x + e || middle.y > samples->high.y + e || middle.z > samples->high.z + e)
    {
        return;
    }
    samples->faces++;
    samples->sum += brightness;
}

// the faces lining the hole in the chunk's meshes: their count, and their vertices' mean brightness (0 to 255)
// and the faces around it (their middles within 4 voxels of its), their mean brightness in around
static inline int zox_tst_dig_measure(ecs* world, entity chunk, byte3 at, float* brightness, float* around) {
    zox_tst_dig_samples samples = {
        .at = at, .scale = 1,
        .low = { at.x, at.y, at.z },
        .high = { at.x + 1, at.y + 1, at.z + 1 },
        .middle = { at.x + 0.5f, at.y + 0.5f, at.z + 0.5f }
    };
    int read = 0;
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    for (uint i = 0; i < count; i++) {
        if (zox_has(meshes[i], BuildMesh) || zox_has(meshes[i], BuildMeshColors) || zox_has(meshes[i], MeshDirty)) {
            return -1;
        }
        read += zox_tst_mesh_faces(world, chunk, chunk, meshes[i], zox_tst_dig_sample_face, &samples);
    }
    if (!read || !samples.faces) {
        return -1;
    }
    *brightness = samples.faces ? (float) (samples.sum / (samples.faces * 4)) : 0;
    *around = samples.around_faces ? (float) (samples.around_sum / (samples.around_faces * 4)) : 0;
    return samples.faces;
}

byte zox_tst_dig_light_ready(ecs* world) {
    zox_tst_progress(zox_tst_dig_stage * 1000 + zox_tst_dig_frame);
    if (zox_tst_dig_stage == 0) {
        zox_tst_waiting = "a hand-built sunlit block in the manual chunk fixture";
        if (!zox_tst_chunk3_parent_ready(world)) {
            return 0;
        }
        const entity chunk = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
        zox_tst_dig_chunk = chunk;
        zox_tst_dig_at = (byte3) { 8, 8, 8 };
        zox_tst_dig_scale = zox_getv(chunk, BlockScale);
        const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        zox_tst_check(solid != 0, "no solid block in the fixture realm");
        if (!solid) {
            return 1;
        }
        for (byte i = 0; i < 6; i++) {
            a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue),
                (VoxelNodeUpdate) { .value = solid, .position = { zox_tst_dig_sides[i].x, zox_tst_dig_sides[i].y, zox_tst_dig_sides[i].z } });
        }
        zox_tst_dig_stage = 2;
        return 0;
    }
    if (zox_tst_dig_stage == 2) {
        zox_tst_waiting = "the fixture block's mesh and lights";
        if (!zox_tst_chunk3_parent_ready(world)) {
            return 0;
        }
        const int before = zox_tst_dig_measure(world, zox_tst_dig_chunk, zox_tst_dig_at, &(float) { 0 }, &zox_tst_dig_around_before);
        if (before < 0 || zox_chunk_lighting_busy(world, zox_tst_dig_chunk)) {
            return 0;
        }
        zox_log("[tst] digging [%ix%ix%i], faces there before [%i]", zox_tst_dig_at.x, zox_tst_dig_at.y, zox_tst_dig_at.z, before);
        a_VoxelNodeQueue(zox_getm(zox_tst_dig_chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = 0, .position = zox_tst_dig_at });
        zox_tst_dig_stage = 1;
        return 0;
    }
    zox_tst_waiting = "the hole's faces over a second";
    const int f = zox_tst_dig_frame;
    const int measured = zox_tst_dig_measure(world, zox_tst_dig_chunk, zox_tst_dig_at, &zox_tst_dig_bright[f], &zox_tst_dig_around[f]);
    zox_tst_dig_faces[f] = measured;
    if (zox_tst_dig_faces[f] < 0) {
        zox_tst_dig_faces[f] = f ? zox_tst_dig_faces[f - 1] : 0;
        zox_tst_dig_bright[f] = f ? zox_tst_dig_bright[f - 1] : 0;
        zox_tst_dig_around[f] = f ? zox_tst_dig_around[f - 1] : zox_tst_dig_around_before;
    }
    const int expected = getenv("zox_tst_dig_edge") ? 4 : 5;
    const byte settled = measured >= 0 && zox_tst_dig_faces[f] >= expected && !zox_chunk_lighting_busy(world, zox_tst_dig_chunk);
    if (settled) {
        if (zox_tst_dig_first < 0) {
            zox_tst_dig_first = f;
        }
        zox_tst_dig_settled_faces = zox_tst_dig_faces[f];
        zox_tst_dig_settled_bright = zox_tst_dig_bright[f];
        zox_tst_dig_settled_around = zox_tst_dig_around[f];
    }
    zox_tst_dig_frame++;
    return settled || zox_tst_dig_frame >= zox_tst_dig_frames;
}

void zox_tst_dig_light_check(ecs* world) {
    const float settled = zox_tst_dig_settled_bright;
    const int all = zox_tst_dig_settled_faces;
    int dark = 0, first = -1;
    for (int f = 0; f < zox_tst_dig_frame; f++) {
        if (zox_tst_dig_faces[f] == all && first < 0) {
            first = f;
        }
        const float around_low = float_min(zox_tst_dig_around_before, zox_tst_dig_settled_around) * 0.85f;
        const float around_high = float_max(zox_tst_dig_around_before, zox_tst_dig_settled_around) * 1.15f;
        const byte darker = (first >= 0 && fabsf(zox_tst_dig_bright[f] - settled) > settled * 0.15f) ||
            zox_tst_dig_around[f] < around_low || zox_tst_dig_around[f] > around_high;
        dark += darker;
        if (f < 12 || darker) {
            zox_log("[tst] frame [%i] hole faces [%i] brightness [%.0f] around [%.0f]%s", f, zox_tst_dig_faces[f], zox_tst_dig_bright[f], zox_tst_dig_around[f], darker ? " FLASH" : "");
        }
    }
    zox_log("[tst] [metric] dig_light faces show at frame [%i], settle at brightness [%.0f], around it [%.0f] to [%.0f], [%i] frames flash", first, settled, zox_tst_dig_around_before, zox_tst_dig_settled_around, dark);
    const int expected = getenv("zox_tst_dig_edge") ? 4 : 5;    // on the edge its fifth is the neighbour chunk's
    zox_tst_check(first >= 0 && all >= expected, "the hole's faces never showed (or not [%i] of them: [%i])", expected, all);
    zox_tst_check(!dark, "the hole's faces were off the light they settle at for [%i] frames (a flash)", dark);
}
