// A deterministic seam fixture: explicit blocks and 27 chunks, no generated realm, terrain or streamer
#define zox_tst_sf_chunks_count 27
entity zox_tst_sf_manager = 0;
entity zox_tst_sf_tilemap = 0;
entity zox_tst_sf_parent = 0;
entity zox_tst_sf_chunks[zox_tst_sf_chunks_count];
byte zox_tst_sf_solid = 1;
byte zox_tst_sf_liquid = 2;
byte zox_tst_sf_glow = 0;
byte zox_tst_sf_delayed = 0;
int zox_tst_sf_first_right_faces = 0;

static void zox_tst_sf_first_right_face(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) world;
    (void) terrain;
    (void) data;
    int3 a, b;
    if (zox_tst_mesh_face_cells(face, &a, &b) != 0) {
        return;
    }
    const float x = face->origin.x + (face->corners[0].x + face->corners[2].x) * 0.5f;
    zox_tst_sf_first_right_faces += fabsf(x - 16) < 0.001f;
}

static inline byte zox_tst_sf_delaying() {
    return zox_tst_active && !strcmp(zox_tst_active->name, "chunk_mesh_faces");
}

static inline byte zox_tst_sf_underside() {
    return zox_tst_active && (!strcmp(zox_tst_active->name, "terrain_meshing_underside") ||
        !strcmp(zox_tst_active->name, "terrain_meshing_depth5") || !strcmp(zox_tst_active->name, "chunk_mesh_faces"));
}

static inline int zox_tst_sf_index(int3 p) {
    return (p.x + 1) * 9 + (p.y + 1) * 3 + p.z + 1;
}

static inline entity zox_tst_sf_chunk(int3 p) {
    const int i = zox_tst_sf_index(p);
    return i >= 0 && i < zox_tst_sf_chunks_count ? zox_tst_sf_chunks[i] : 0;
}

static inline int zox_tst_sf_height(int x, int z) {
    return 12 + (int) floorf(5 * sinf(x * 0.4f) + 4 * cosf(z * 0.33f));
}


// voxels at a chunk's current depth, sampled from the same world surface on every regeneration
static inline void zox_tst_sf_generate(ecs* world, entity chunk) {
    const int full = octree_size(terrain_depth);
    const int3 c = zox_getv(chunk, ChunkPosition);
    const byte depth = zox_getv(chunk, NodeDepth);
    const int length = octree_size(depth), scale = 1 << (terrain_depth - depth);
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    VoxelNode* voxels = zox_getm(chunk, VoxelNode);
    collapse_VoxelNode(voxels);
    voxels->value = 0;
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const int height = zox_tst_sf_height(c.x * full + x * scale, c.z * full + z * scale);
        for (int y = 0; y < length; y++) {
            const int world_y = c.y * full + y * scale;
            if (world_y >= 0 && world_y <= height) {
                set_clean_VoxelNode(voxels, depth, (byte3) { x, y, z }, zox_tst_sf_solid);
            }
        }
    }
    if (zox_tst_sf_glow && c.x == 0 && c.y == -1 && c.z == 0) {
        set_clean_VoxelNode(voxels, depth, (byte3) { 8, 8, 8 }, zox_tst_sf_glow);
    }
    zox_octree_lock_end(lock);
    zox_setv(chunk, GenerateChunk, zox_generate_terrain_sunlight);
}

static inline entity zox_tst_sf_spawn_chunk(ecs* world, int3 p, byte depth) {
    const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_sf_parent, p, depth);
    zox_tst_sf_chunks[zox_tst_sf_index(p)] = chunk;
    if (p.y == 1) {
        zox_add(chunk, SunnyChunk);
    } else if (p.y == -1) {
        zox_add(chunk, BottomChunk);
    }
    zox_tst_sf_generate(world, chunk);
    return chunk;
}

static inline entity zox_tst_sf_spawn_empty(ecs* world, int3 p, byte depth) {
    const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_sf_parent, p, depth);
    zox_tst_sf_chunks[zox_tst_sf_index(p)] = chunk;
    if (p.y == 1) {
        zox_add(chunk, SunnyChunk);
    } else if (p.y == -1) {
        zox_add(chunk, BottomChunk);
    }
    return chunk;
}

static inline void zox_tst_sf_edit(ecs* world, entity chunk, byte3 position, byte value) {
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value, .position = position });
}

static inline void zox_tst_sf_depth(ecs* world, int3 p, byte depth) {
    const entity chunk = zox_tst_sf_chunk(p);
    if (!zox_valid(chunk) || zox_getv(chunk, RenderDepth) == depth) {
        return;
    }
    zox_setv(chunk, RenderDepth, depth);
    chunk_neighbors_rebuild_sides(world, chunk);
    zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_start);
}

static inline void zox_tst_sf_column_depth(ecs* world, int x, byte depth) {
    for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
        zox_tst_sf_depth(world, (int3) { x, y, z }, depth);
    }
}

static inline void zox_tst_sf_row_depth(ecs* world, int z, byte depth) {
    for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) {
        zox_tst_sf_depth(world, (int3) { x, y, z }, depth);
    }
}

static inline void zox_tst_sf_layer_depth(ecs* world, int y, byte depth) {
    for (int x = -1; x <= 1; x++) for (int z = -1; z <= 1; z++) {
        zox_tst_sf_depth(world, (int3) { x, y, z }, depth);
    }
}

static inline void zox_tst_sf_unload(ecs* world, int x) {
    ChunkLinks* links = zox_get_mut(zox_tst_sf_parent, ChunkLinks);
    for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
        const int3 p = { x, y, z };
        const int i = zox_tst_sf_index(p);
        const entity chunk = zox_tst_sf_chunks[i];
        if (zox_valid(chunk)) {
            chunk3_unload(world, chunk, links, p, 0);
            zox_tst_sf_chunks[i] = 0;
        }
    }
}

static inline void zox_tst_sf_respawn(ecs* world, int x, byte depth) {
    for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
        zox_tst_sf_spawn_chunk(world, (int3) { x, y, z }, depth);
    }
}

static inline byte zox_tst_sf_settled(ecs* world) {
    return zox_tst_sf_parent && !zox_tst_chunks_busy(world, zox_tst_sf_parent);
}

static inline void zox_tst_sf_generating(ecs* world) {
    for (int i = 0; i < zox_tst_sf_chunks_count; i++) {
        const entity chunk = zox_tst_sf_chunks[i];
        if (zox_valid(chunk) && zox_has(chunk, GenerateChunk) &&
            zox_getv(chunk, GenerateChunk) == zox_generate_terrain_landfill)
        {
            zox_tst_sf_generate(world, chunk);
        }
    }
}

entity zox_tst_sf_ready(ecs* world) {
    if (!zox_tst_sf_manager) {
        zox_tst_sf_manager = zox_tst_blocks_manager(world);
        zox_tst_blocks_add(world, zox_tst_sf_manager, zox_block_material_solid,
            (color) { 120, 100, 80, 255 });
        const entity liquid = zox_tst_blocks_add(world, zox_tst_sf_manager, zox_block_material_liquid,
            (color) { 40, 90, 160, zox_water_alpha });
        zox_tst_sf_liquid = zox_getv(liquid, BlockIndex);
        if (zox_tst_sf_underside()) {
            const entity glow = zox_tst_blocks_add(world, zox_tst_sf_manager, zox_block_material_solid,
                (color) { 220, 180, 90, 255 });
            zox_setv(glow, BlockGlow, 85);
            zox_setv(glow, BlockLight, 230);
            zox_tst_sf_glow = zox_getv(glow, BlockIndex);
        }
        return 0;
    }
    if (!zox_tst_sf_tilemap) {
        zox_tst_sf_tilemap = zox_tst_blocks_tilemap(world, zox_tst_sf_manager);
        return 0;
    }
    if (!zox_tst_sf_parent) {
        zox_tst_sf_parent = spawn_chunk3_parent_textured(world, prefab_chunk3_parent, zox_tst_sf_manager,
            zox_tst_sf_manager, zox_tst_sf_tilemap, terrain_depth, 0.5f);
        for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
            if (zox_tst_sf_delaying() && x == 1) {
                zox_tst_sf_spawn_empty(world, (int3) { x, y, z }, terrain_depth);
                continue;
            }
            zox_tst_sf_spawn_chunk(world, (int3) { x, y, z }, terrain_depth);
        }
        return 0;
    }
    if (zox_tst_sf_delaying() && !zox_tst_sf_delayed) {
        const entity middle = zox_tst_sf_chunk((int3) { 0, 0, 0 });
        const entity material = zox_valid(middle) ? get_chunk_material(world, middle, zox_block_material_solid) : 0;
        const entity mesh = zox_valid(material) ? zox_get_link(world, material, ActiveMesh) : 0;
        if (!zox_valid(mesh) || !zox_has(mesh, MeshBuilt) || zox_has(mesh, MeshDirty)) {
            return 0;
        }
        zox_tst_chunk_mesh_faces(world, zox_tst_sf_parent, middle, zox_tst_sf_first_right_face, NULL);
        zox_log("[tst] chunk_mesh_faces: centre had [%i] outer faces before its delayed neighbour",
            zox_tst_sf_first_right_faces);
        zox_tst_sf_delayed = 1;
        for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
            zox_tst_sf_generate(world, zox_tst_sf_chunk((int3) { 1, y, z }));
        }
        return 0;
    }
    return zox_tst_sf_settled(world) ? zox_tst_sf_parent : 0;
}

void zox_tst_sf_underside_audit(ecs* world, zox_tst_mesh_face_fun fun) {
    for (int i = 0; i < zox_tst_sf_chunks_count; i++) {
        const entity chunk = zox_tst_sf_chunks[i];
        if (zox_valid(chunk)) {
            zox_tst_chunk_mesh_faces(world, zox_tst_sf_parent, chunk, fun, NULL);
        }
    }
}
