// tst helpers: chunk lighting, for tests that build something in a chunk and read its light (in the trees and in the
//  meshes): sealed_dark, generated_dark, game test town_light
//  - the room helpers are in glow_relight.c (zox_tst_room_settled: its lights settled, zox_tst_room_light, _set)
//  - channels: zox_light_sky, zox_light_block, or zox_tst_light_both (the brighter, as meshes once read)
#define zox_tst_light_both 255

// a block's light by its terrain position, a channel's (or the brighter of both), 0 where no chunk is
static inline byte zox_tst_light_at(ecs* world, entity terrain, int3 block, byte channel) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    if (!zox_valid(chunk)) {
        return 0;
    }
    if (channel == zox_tst_light_both) {
        return chunk_light_brightest(world, chunk, zox_getv(chunk, NodeDepth), local);
    }
    const LightOctree* lights = chunk_lights(world, chunk, channel);
    return lights ? getv_LightOctree(lights, zox_getv(chunk, NodeDepth), local) : 0;
}

// a voxel on a box's shell (min to max, both in): a wall, its floor or its roof
static inline byte zox_tst_box_shell(byte3 min, byte3 max, byte3 p) {
    return p.x == min.x || p.x == max.x || p.y == min.y || p.y == max.y || p.z == min.z || p.z == max.z;
}

// a chunk whose lights are all dark with sunlight right above air in it (sunlit air on the bottom of the chunk above,
// over air at its top): its lights cleared and never lit again
static inline byte zox_tst_unlit_under_sun(ecs* world, entity chunk) {
    const LightOctree* lights = zox_get(chunk, LightOctree);
    if (has_children_LightOctree(lights) || lights->value > darklight) {
        return 0;
    }
    const entity above = zox_get(chunk, ChunkNeighbors)->value[direction_up];
    if (!zox_valid(above) || !zox_has(above, LightOctree)) {
        return 0;
    }
    const LightOctree* above_lights = zox_get(above, LightOctree);
    const VoxelNode* above_voxels = zox_get(above, VoxelNode);
    const byte depth = zox_getv(above, NodeDepth);
    const int size = octree_size(depth);
    const VoxelNode* voxels = zox_get(chunk, VoxelNode);
    const byte my_depth = zox_getv(chunk, NodeDepth);
    const int my_size = octree_size(my_depth);
    for (int x = 0; x < size; x++) {
        for (int z = 0; z < size; z++) {
            const byte3 at = { x, 0, z };
            if (getv_VoxelNode(above_voxels, depth, at) || getv_LightOctree(above_lights, depth, at) < sunlight) {
                continue;
            }
            const int mx = my_depth >= depth ? x << (my_depth - depth) : x >> (depth - my_depth);
            const int mz = my_depth >= depth ? z << (my_depth - depth) : z >> (depth - my_depth);
            if (!getv_VoxelNode(voxels, my_depth, (byte3) { mx, my_size - 1, mz })) {
                return 1;
            }
        }
    }
    return 0;
}

// a hollow box of value into a chunk: generated (straight into its voxels as a town's walls are, set_clean_VoxelNode,
//  no edit: nothing darkened or relit) or else an edit (its VoxelNodeQueue, as a player builds)
static inline void zox_tst_box_write(ecs* world, entity chunk, byte3 min, byte3 max, byte value, byte generated) {
    const byte depth = zox_getv(chunk, NodeDepth);
    spinlock* lock = generated ? zox_octree_lock(world, chunk) : NULL;
    if (lock) {
        zox_octree_lock_begin(lock);
    }
    VoxelNode* voxels = generated ? zox_getm(chunk, VoxelNode) : NULL;
    for (byte x = min.x; x <= max.x; x++) for (byte y = min.y; y <= max.y; y++) for (byte z = min.z; z <= max.z; z++) {
        const byte3 p = { x, y, z };
        if (!zox_tst_box_shell(min, max, p)) {
            continue;
        }
        if (generated) {
            set_clean_VoxelNode(voxels, depth, p, value);
        } else {
            zox_tst_room_set(world, chunk, p, value, 0);
        }
    }
    if (lock) {
        zox_octree_lock_end(lock);
    }
}

// a box's light: its shell's and its inside's brightest, and how many voxels over darklight
typedef struct {
    byte walls;
    byte inside;
    int walls_lit;
    int inside_lit;
    int inside_count;
} zox_tst_box_light;

static inline zox_tst_box_light zox_tst_box_lights(ecs* world, entity chunk, byte3 min, byte3 max, byte channel) {
    zox_tst_box_light out = { 0 };
    const byte depth = zox_getv(chunk, NodeDepth);
    const LightOctree* lights = channel == zox_tst_light_both ? NULL : chunk_lights(world, chunk, channel);
    for (byte x = min.x; x <= max.x; x++) for (byte y = min.y; y <= max.y; y++) for (byte z = min.z; z <= max.z; z++) {
        const byte3 p = { x, y, z };
        const byte light = channel == zox_tst_light_both ? chunk_light_brightest(world, chunk, depth, p) :
            lights ? getv_LightOctree(lights, depth, p) : 0;
        if (zox_tst_box_shell(min, max, p)) {
            out.walls = light > out.walls ? light : out.walls;
            out.walls_lit += light > darklight;
        } else {
            out.inside = light > out.inside ? light : out.inside;
            out.inside_lit += light > darklight;
            out.inside_count++;
        }
    }
    return out;
}

// a chunk sent through its light stage, as its generation ends (GenerateChunk at zox_generate_terrain_sunlight: its
//  lights cleared, sunbeams and its neighbours' light into it, lights3 generated.c); done once GenerateChunk's off
static inline void zox_tst_chunk_light_stage(ecs* world, entity chunk) {
    zox_setv(chunk, GenerateChunk, zox_generate_terrain_sunlight);
}

static inline byte zox_tst_chunk_light_stage_done(ecs* world, entity chunk) {
    return !zox_has(chunk, GenerateChunk) || !zox_getv(chunk, GenerateChunk);
}

// a mesh face as drawn: its 4 corners in voxels (the chunk's, full detail), its brightest corner lights, sky's and
//  blocks', the chunk it's in, and whether it's a liquid's
typedef struct {
    entity chunk;
    entity mesh;
    int index;
    int3 origin;        // its chunk's first voxel in the terrain
    byte liquid;        // its mesh's material is a liquid's (water, oil)
    float3 corners[4];
    byte sky;
    byte block;
    byte sky_least;     // its darkest corner's sky light: a face partly dark (lights not yet in at a corner)
} zox_tst_mesh_face;

typedef void (*zox_tst_mesh_face_fun)(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data);

// each face of one of a chunk's meshes, read from what's drawn: gpu its vertex buffer and its vertex lights (a uint
//  the sky's 4 corners, then blocks'), cpu its vertices and colours (r the sky's, g blocks'); corners in full detail
//  voxels (the terrain's depth) whatever its lod; returns the faces read. A mesh mid swap too (the one drawn, its depth
//  not its chunk's yet: tst lod_light_flash)
static inline int zox_tst_mesh_faces(ecs* world, entity terrain, entity chunk, entity mesh, zox_tst_mesh_face_fun fun, void* data) {
    const byte depth = zox_getv(terrain, NodeDepth);
    const int side = octree_size(depth);
    const int3 cp = zox_getv(chunk, ChunkPosition);
    zox_tst_mesh_face face = { .chunk = chunk, .mesh = mesh, .origin = { cp.x * side, cp.y * side, cp.z * side } };
    const float block_scale = zox_getv(terrain, BlockScale);
    const byte mesh_depth = zox_getv(mesh, RenderDepth);
    if (mesh_depth > depth) {
        return 0;
    }
    int read = 0;
    const float to_cells = (float) (1 << (depth - mesh_depth));     // a gpu vertex is in voxels at its depth
    const entity material = zox_get_parent(world, mesh);
    face.liquid = zox_valid(material) && zox_has(material, BlockMaterial) && block_material_liquid(zox_getv(material, BlockMaterial));
    if (zox_has(mesh, GpuMesh)) {
        if (!zox_getv(mesh, MeshRenderCount) || !zox_getv(mesh, VaoGPULink)) {
            return 0;
        }
        uint indices = 0;
        if (!zox_gpu_storage_read(zox_getv(mesh, MeshCommandGPULink).x, 0, sizeof(uint), &indices)) {
            return 0;
        }
        uint n = indices / 6;
        n = n > zox_getv(mesh, MeshFaceRoom) ? zox_getv(mesh, MeshFaceRoom) : n;
        float4* vertices = n ? malloc((size_t) n * 4 * sizeof(float4)) : NULL;
        uint* lights = n ? malloc((size_t) n * 4 * 2 * sizeof(uint)) : NULL;
        if (vertices && lights &&
            zox_gpu_storage_read(zox_getv(mesh, MeshGPULink).y, 0, (size_t) n * 4 * sizeof(float4), vertices) &&
            zox_gpu_storage_read(zox_getv(mesh, ColorsGPULink), 0, (size_t) n * 4 * 2 * sizeof(uint), lights))
        {
            for (uint f = 0; f < n; f++) {
                face.index = f;
                face.sky = face.block = 0;
                face.sky_least = 255;
                for (byte k = 0; k < 4; k++) {
                    const float4 v = vertices[f * 4 + k];
                    face.corners[k] = (float3) { v.x * to_cells, v.y * to_cells, v.z * to_cells };
                    // each vertex holds its face's 4 corners, a byte each
                    const byte s = (lights[f * 4 * 2] >> (k * 8)) & 255, b = (lights[f * 4 * 2 + 1] >> (k * 8)) & 255;
                    face.sky = s > face.sky ? s : face.sky;
                    face.sky_least = s < face.sky_least ? s : face.sky_least;
                    face.block = b > face.block ? b : face.block;
                }
                fun(world, terrain, &face, data);
                read++;
            }
        }
        free(vertices);
        free(lights);
        return read;
    }
    const MeshVertices* vertices = zox_has(mesh, MeshVertices) ? zox_get(mesh, MeshVertices) : NULL;
    const MeshColors* colors = zox_has(mesh, MeshColors) ? zox_get(mesh, MeshColors) : NULL;
    if (!vertices || !colors || colors->length < vertices->length) {
        return 0;
    }
    for (int f = 0; f < vertices->length / 4; f++) {
        face.index = f;
        face.sky = face.block = 0;
        face.sky_least = 255;
        for (byte k = 0; k < 4; k++) {
            const float3 v = vertices->value[f * 4 + k];
            face.corners[k] = (float3) { v.x / block_scale, v.y / block_scale, v.z / block_scale };
            const color c = colors->value[f * 4 + k];
            face.sky = c.r > face.sky ? c.r : face.sky;
            face.sky_least = c.r < face.sky_least ? c.r : face.sky_least;
            face.block = c.g > face.block ? c.g : face.block;
        }
        fun(world, terrain, &face, data);
        read++;
    }
    return read;
}

// each face of a chunk's shown meshes (its lod's: RenderDepth its chunk's, not Disabled), zox_tst_mesh_faces each
static inline int zox_tst_chunk_mesh_faces(ecs* world, entity terrain, entity chunk, zox_tst_mesh_face_fun fun, void* data) {
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    int read = 0;
    for (uint i = 0; i < count; i++) {
        const entity mesh = meshes[i];
        if (zox_has(mesh, Disabled) || zox_getv(mesh, RenderDepth) != zox_getv(chunk, RenderDepth)) {
            continue;
        }
        read += zox_tst_mesh_faces(world, terrain, chunk, mesh, fun, data);
    }
    return read;
}

// a face's axis (its corners all alike along it, 3 if none) and the two cells either side of it, in the terrain:
//  a cell of the face's side + along its axis is a, the other b
static inline byte zox_tst_mesh_face_cells(const zox_tst_mesh_face* face, int3* a, int3* b) {
    const float3* c = face->corners;
    byte axis = 3;
    for (byte i = 0; i < 3; i++) {
        const float v = i == 0 ? c[0].x : i == 1 ? c[0].y : c[0].z;
        byte same = 1;
        for (byte k = 1; k < 4; k++) {
            same &= (i == 0 ? c[k].x : i == 1 ? c[k].y : c[k].z) == v;
        }
        if (same) {
            axis = i;
        }
    }
    if (axis == 3) {
        return 3;
    }
    const float3 mid = { (c[0].x + c[2].x) * 0.5f, (c[0].y + c[2].y) * 0.5f, (c[0].z + c[2].z) * 0.5f };
    *a = (int3) { face->origin.x + (int) floorf(mid.x), face->origin.y + (int) floorf(mid.y), face->origin.z + (int) floorf(mid.z) };
    *b = *a;
    if (axis == 0) b->x -= 1;
    else if (axis == 1) b->y -= 1;
    else b->z -= 1;
    return axis;
}

// the brightest of the 3x3 air cells in front of a face (its plane through front, across axis): a corner's light is
//  an average of those, never brighter; a solid's light isn't seen (it lit corners beside it: tst generated_dark)
static inline byte zox_tst_face_light_bound(ecs* world, entity terrain, int3 front, byte axis, byte channel) {
    byte most = 0;
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        int3 p = front;
        if (axis == 0) { p.y += a; p.z += b; }
        else if (axis == 1) { p.x += a; p.z += b; }
        else { p.x += a; p.y += b; }
        if (terrain_voxel_at(world, terrain, p) != 0) {
            continue;
        }
        const byte l = zox_tst_light_at(world, terrain, p, channel);
        most = l > most ? l : most;
    }
    return most;
}
