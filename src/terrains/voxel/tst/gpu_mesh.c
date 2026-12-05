// tst: terrain_gpu_mesh, manual terrain chunks' solid meshes made on the gpu (lights3/sys/gpu_mesh.c)
//  - gpu meshing on (its setup, as --gpu_meshing), the shared 27-chunk fixture, no realm or streamer
//  - waits till every gpu mesh revision is built (counted, it fit) and none is meshing, then for each active one: no cpu mesh was
//      built for it, its draw count is its faces, and its faces are a reference's from its chunk's smooth grid (the shader's
//      rule on the cpu: its material's voxels, faces its neighbours, maybe in the next chunk, don't hide, into a
//      missing chunk only the top), so the right chunk, depth, material and neighbours were meshed
//  - disabled cached revisions are excluded: their geometry can legitimately describe an older neighbour set; active
//      borders, including mixed lods, are the current-state oracle (stream_seams covers the settled border groups)
//  - run: bash bsh/tst.sh terrain_gpu_mesh
static inline entity zox_tst_sf_ready(ecs* world);
static inline void zox_tst_sf_generating(ecs* world);
void zox_tst_sf_underside_audit(ecs* world, zox_tst_mesh_face_fun fun);
static inline byte zox_tst_sf_delaying();
extern byte zox_tst_sf_delayed;
extern int zox_tst_sf_first_right_faces;
double zox_tst_gpu_terrain_settled = 0;
int zox_tst_gpu_terrain_meshes = 0;

void zox_tst_gpu_terrain_setup() {
    zox_tst_world_setup();
    zox_chunks3_gpu_meshing = 1;
}

// Wait for every revision, including cached ones: an active-only count can settle transiently while the world is loading.
static inline int zox_tst_gpu_terrain_count(ecs* world, int* settled) {
    int count = 0;
    *settled = 0;
    zox_each_begin(MeshFence);
        zox_each_o(MeshFence, fence);
        if (!zox_has(e, GpuMesh) || !zox_has(e, ChunkMesh)) {
            continue;   // a vox model's gpu mesh has one too (chunks3/sys/vox_gpu.c)
        }
        count++;
        *settled += !fence->value && zox_has(e, MeshBuilt) && !zox_has(e, BuildMesh) && !zox_has(e, BuildMeshColors) &&
            !zox_has(e, MeshDirty);
    zox_each_end();
    return count;
}

byte zox_tst_gpu_terrain_ready(ecs* world) {
    zox_tst_sf_generating(world);
    const entity parent = zox_tst_sf_ready(world);
    if (!parent) {
        zox_tst_waiting = "the manual chunks";
        return 0;
    }
    zox_tst_waiting = "every gpu chunk mesh built and lit";
    int settled = 0;
    const int count = zox_tst_gpu_terrain_count(world, &settled);
    const int busy = zox_tst_chunks_busy(world, parent);
    zox_tst_progress(count * 1000 + settled);
    zox_tst_gpu_terrain_meshes = count;
    zox_tst_gpu_terrain_settled = count && settled == count && !busy ? zox_tst_gpu_terrain_settled + 1 : 0;
    return zox_tst_gpu_terrain_settled >= 3;
}

// the faces of a material in a chunk's smooth grid, as the shader meshes them
static inline uint zox_tst_gpu_terrain_reference(const smooth_grid* grid, byte depth, const byte* materials, byte material) {
    const int size = octree_size(depth);
    const int length = grid->length;
    uint faces = 0;
    for (int x = 0; x < size; x++) for (int y = 0; y < size; y++) for (int z = 0; z < size; z++) {
        const byte voxel = grid->voxels[((x + 1) * length + y + 1) * length + z + 1];
        if (!voxel || materials[voxel] != material) {
            continue;
        }
        for (byte d = 0; d < 6; d++) {
            const int3 n = int3_add((int3) { x, y, z }, get_direction_int3(d));
            const int sx = n.x < 0 ? -1 : n.x >= size, sy = n.y < 0 ? -1 : n.y >= size, sz = n.z < 0 ? -1 : n.z >= size;
            if ((sx || sy || sz) && !grid->voxels_present[OCTREE_INDEX(sx, sy, sz)]) {
                faces += d == direction_up;
                continue;
            }
            const byte next = grid->voxels[((n.x + 1) * length + n.y + 1) * length + n.z + 1];
            faces += !block_material_hides(materials[next], material);
        }
    }
    return faces;
}

void zox_tst_gpu_terrain_check(ecs* world) {
    int meshes = 0, wrong = 0, cpu_built = 0, bad_count = 0, cached = 0;
    uint faces_total = 0, room_total = 0;
    byte materials[256];
    entity manager_cached = 0;
    zox_each_begin(MeshFence);
        if (!zox_has(e, GpuMesh) || !zox_has(e, ChunkMesh)) {
            continue;   // terrain's, not a vox model's
        }
        const entity material = zox_get_parent(world, e);
        const entity chunk = zox_valid(material) ? zox_get_parent(world, material) : 0;
        if (!zox_valid(chunk)) {
            continue;
        }
        if (zox_has(e, Disabled) || zox_get_link(world, material, ActiveMesh) != e) {
            cached++;
            continue;
        }
        meshes++;
        const byte depth = zox_getv(e, RenderDepth);
        uint faces = 0;
        zox_gpu_storage_read(zox_getv(e, MeshCommandGPULink).y, 0, sizeof(uint), &faces);
        faces_total += faces;
        room_total += zox_getv(e, MeshFaceRoom);
        cpu_built += zox_get(e, MeshVertices)->length != 0;
        bad_count += zox_getv(e, MeshRenderCount) != faces * 6;
        const entity manager = zox_get_link(world, chunk, BlockManagerLink);
        if (manager != manager_cached) {
            manager_cached = manager;
            get_block_materials(world, manager, materials);
        }
        entity nearby_chunks[27];
        const LightOctree* nearby_lights[27];
        const VoxelNode* nearby_voxels[27];
        spinlock* lights_locks[27];
        spinlock* voxels_locks[27];
        fetch_nearby_chunks(world, chunk, zox_get(chunk, ChunkNeighbors)->value, nearby_chunks);
        fetch_nearby_lights(world, nearby_chunks, nearby_lights, lights_locks);
        fetch_nearby_voxels(world, nearby_chunks, nearby_voxels, voxels_locks);
        smooth_grid grid = { 0 };
        if (smooth_grid_fill(&grid, nearby_lights, lights_locks, nearby_voxels, voxels_locks, depth)) {
            const uint reference = zox_tst_gpu_terrain_reference(&grid, depth, materials, zox_getv(material, BlockMaterial));
            if (reference != faces) {
                if (!wrong) {
                    zox_tst_check(0, "chunk [%s] mesh depth [%i]: gpu [%u] faces, the reference [%u]",
                        zox_getn(chunk), depth, faces, reference);
                }
                wrong++;
            }
        }
        free(grid.lights);
    zox_each_end();
    zox_tst_check(meshes, "no gpu chunk meshes");
    zox_tst_check(!wrong, "[%i] of [%i] gpu meshes have other faces than their chunk's", wrong, meshes);
    zox_tst_check(!cpu_built, "[%i] gpu meshes were built on the cpu too", cpu_built);
    zox_tst_check(!bad_count, "[%i] gpu meshes' draw counts aren't their faces", bad_count);
    zox_log("[tst] [metric] terrain_gpu_mesh: [%i] active gpu chunk meshes, [%u] faces, room for [%u] (%.0f%% used), [%u] grew, [%i] cached revisions excluded",
        meshes, faces_total, room_total, room_total ? 100.0 * faces_total / room_total : 0.0, zox_chunk_gpu_meshes_grown, cached);
}

// # terrain_meshing_view

// tst: terrain_meshing_view, the manual fixture's terrain from 4 fixed views, no hud, no player: the same shot with
//  cpu meshing and with --gpu_meshing (bash bsh/compare_meshing.sh compares them), tst/terrain_meshing_view.ppm
//  - waits till every chunk mesh is built and lit for 3 frames, then the shot
//  - terrain_meshing_underside uses two low free-roam views, exposing internal faces the top-down shots miss;
//    terrain_meshing_depth5 uses those views with 32³ terrain chunks
extern byte nohud;
extern char zox_screenshot_request[256];
byte zox_tst_meshing_view_stage = 0;
int zox_tst_meshing_view_meshes = 0;
uint zox_tst_meshing_view_drawn = 0;
double zox_tst_meshing_view_settled = 0;

// chunk meshes, and how many are built, lit and not changing
static inline int zox_tst_meshing_view_count(ecs* world, int* settled) {
    int count = 0;
    *settled = 0;
    zox_each_begin(MeshRenderCount);
        if (!zox_has(e, ChunkMesh) || zox_has(e, Disabled)) {
            continue;
        }
        count++;
        const byte gpu_busy = zox_has(e, GpuMesh) && zox_getv(e, MeshFence);
        *settled += zox_has(e, MeshBuilt) && !gpu_busy && !zox_has(e, BuildMesh) && !zox_has(e, MeshDirty) &&
            !zox_has(e, BuildMeshColors) && !zox_has(e, MeshColorsDirty);
    zox_each_end();
    return count;
}

static inline byte zox_tst_meshing_view_underside() {
    return zox_tst_active && (!strcmp(zox_tst_active->name, "terrain_meshing_underside") ||
        !strcmp(zox_tst_active->name, "terrain_meshing_depth5") || !strcmp(zox_tst_active->name, "chunk_mesh_faces"));
}

void zox_tst_meshing_view_setup() {
    zox_tst_world_setup();
}

void zox_tst_meshing_depth5_setup() {
    zox_tst_meshing_view_setup();
    terrain_depth = 5;
}

byte zox_tst_meshing_view_ready(ecs* world) {
    zox_tst_sf_generating(world);
    const entity terrain = zox_tst_sf_ready(world);
    if (!terrain) {
        zox_tst_waiting = "the manual chunks";
        return 0;
    }
    if (zox_tst_meshing_view_stage == 0) {
        zox_tst_meshing_view_stage = 1;
        return 0;
    }
    if (zox_tst_meshing_view_stage == 1) {
        zox_tst_waiting = "every chunk mesh built and lit";
        int settled = 0;
        const int count = zox_tst_meshing_view_count(world, &settled);
        zox_tst_progress(count * 1000 + settled);
        zox_tst_meshing_view_meshes = count;
        zox_tst_meshing_view_settled = count && settled == count && !zox_tst_chunks_busy(world, terrain) ?
            zox_tst_meshing_view_settled + 1 : 0;
        if (zox_tst_meshing_view_settled < 3) {
            return 0;
        }
        // 4 views round the origin, looking down at it from a chunk and a half away
        const float span = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
        const byte underside = zox_tst_meshing_view_underside();
        const int view_count = underside ? 2 : 4;
        for (int i = 0; i < view_count; i++) {
            if (underside) {
                const float side = i ? -1.0f : 1.0f;
                const float3 eye = { side * span * 1.2f, -span * (0.8f + 0.3f * i), side * span * 0.6f };
                const entity camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, float3_zero), 70,
                    viewport_grid_cell(i, 2, 1));
                prefab_add_streamer(world, camera);
                zox_set_link(world, camera, StreamLink, terrain);
                zox_setv(camera, StreamerLevel, 1);
                zox_setv(camera, Color, ((color) { 96, 120, 160, 255 }));
                continue;
            }
            const float angle = 0.6f + i * 1.5708f;
            const float3 eye = { cosf(angle) * span * 1.4f, span * (0.9f + 0.3f * i), sinf(angle) * span * 1.4f };
            const float3 target = { 0, span * 0.3f, 0 };
            const entity camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 60, viewport_grid_cell(i, 2, 2));
            prefab_add_streamer(world, camera);
            zox_set_link(world, camera, StreamLink, terrain);
            zox_setv(camera, StreamerLevel, 1);
            zox_setv(camera, Color, ((color) { 96, 120, 160, 255 }));
        }
        nohud = 1;
        const entity game_view = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
        if (zox_valid(game_view)) {
            zox_setv(game_view, RenderDisabled, 1);
        }
        zox_tst_meshing_view_drawn = zox_drawn_chunks;
        zox_tst_meshing_view_stage = 2;
        return 0;
    }
    if (zox_tst_meshing_view_stage == 2) {
        zox_tst_waiting = "all viewport cameras and a real terrain draw";
        const int view_count = zox_tst_meshing_view_underside() ? 2 : 4;
        int views = 0;
        zox_each_begin(CameraViewport);
            const entity texture = zox_get_link(world, e, RenderTextureLink);
            const byte direct = !zox_has(e, RenderCamera) && !zox_valid(texture);
            const byte textured = zox_valid(texture) && zox_getv(texture, TextureGPULink) &&
                !zox_has(texture, RenderTextureDirty) && !zox_has(texture, Initialize) && !zox_has(texture, PreInitialize);
            views += (direct || textured) && !zox_has(e, Initialize) && !zox_has(e, PreInitialize);
        zox_each_end();
        zox_tst_progress(views * 1000000 + zox_drawn_chunks - zox_tst_meshing_view_drawn);
        if (views != view_count || zox_drawn_chunks == zox_tst_meshing_view_drawn) {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("terrain_meshing_view.ppm"));
        zox_tst_meshing_view_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the screenshot";
    return !zox_screenshot_request[0];
}

int zox_tst_meshing_underside_faces = 0;
int zox_tst_meshing_underside_unlit = 0;
int zox_tst_meshing_underside_internal = 0;
byte zox_tst_meshing_underside_most = 0;

static byte zox_tst_meshing_face_direction(ecs* world, const zox_tst_mesh_face* face) {
    if (!zox_has(face->mesh, MeshIndicies)) {
        return 255;
    }
    const MeshIndicies* indices = zox_get(face->mesh, MeshIndicies);
    const int index = face->index;
    for (byte d = 0; d < 6; d++) {
        byte matches = 1;
        for (byte k = 0; k < 6; k++) {
            matches &= indices->value[index * 6 + k] == index * 4 + voxel_face_indicies_n[d * 6 + k];
        }
        if (matches) {
            return d;
        }
    }
    return 255;
}

static void zox_tst_meshing_underside_light(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) world;
    (void) terrain;
    (void) data;
    int3 a, b;
    const byte axis = zox_tst_mesh_face_cells(face, &a, &b);
    if (axis == 3) {
        return;
    }
    const float3 middle = {
        face->origin.x + (face->corners[0].x + face->corners[2].x) * 0.5f,
        face->origin.y + (face->corners[0].y + face->corners[2].y) * 0.5f,
        face->origin.z + (face->corners[0].z + face->corners[2].z) * 0.5f
    };
    const int3 cell = { floorf(middle.x), floorf(middle.y), floorf(middle.z) };
    int3 plus = cell, minus = cell;
    if (axis == 0) { minus.x--; } else if (axis == 1) { minus.y--; } else { minus.z--; }
    const int above = terrain_voxel_at(world, terrain, plus);
    const int below = terrain_voxel_at(world, terrain, minus);
    static entity materials_chunk = 0;
    static byte materials[256];
    if (materials_chunk != face->chunk) {
        materials_chunk = face->chunk;
        get_block_materials(world, zox_get_link(world, face->chunk, BlockManagerLink), materials);
    }
    const entity mesh_material = zox_get_parent(world, face->mesh);
    const byte material = zox_valid(mesh_material) && zox_has(mesh_material, BlockMaterial) ?
        zox_getv(mesh_material, BlockMaterial) : zox_block_material_none;
    if (above > 0 && below > 0 && material &&
        block_material_hides(materials[above], material) && block_material_hides(materials[below], material))
    {
        zox_tst_meshing_underside_internal++;
        if (zox_tst_meshing_underside_internal <= 4) {
            const int3 cp = zox_getv(face->chunk, ChunkPosition);
            const byte direction = zox_tst_meshing_face_direction(world, face);
            const int3 source = direction == 0 || direction == 2 || direction == 4 ? plus : minus;
            const int size = octree_size(zox_getv(face->chunk, NodeDepth));
            const byte3 local = { source.x - cp.x * size, source.y - cp.y * size, source.z - cp.z * size };
            const byte sides = zox_valid(face->chunk) ? get_chunk_sides(world, face->chunk, zox_getv(face->chunk, NodeDepth), local) : 0;
            const int3 other = { source.x + (direction == 0 ? -1 : direction == 1 ? 1 : 0),
                source.y + (direction == 2 ? -1 : direction == 3 ? 1 : 0), source.z + (direction == 4 ? -1 : direction == 5 ? 1 : 0) };
            zox_log("[tst] internal face at [%f %f %f], axis [%i], direction [%i], source [%i %i %i] value [%i], other value [%i], sides [%x], chunk [%ix%ix%i], mesh [%s] depth [%i]",
                middle.x, middle.y, middle.z, axis, direction, source.x, source.y, source.z,
                terrain_voxel_at(world, terrain, source), terrain_voxel_at(world, terrain, other), sides, cp.x, cp.y, cp.z,
                zox_getn(face->mesh), zox_getv(face->mesh, RenderDepth));
        }
    }
    if (axis != 1) {
        return;
    }
    const float y = face->origin.y + (face->corners[0].y + face->corners[2].y) * 0.5f;
    if (y > 0) {
        return;
    }
    zox_tst_meshing_underside_faces++;
    zox_tst_meshing_underside_unlit += face->block <= darklight;
    zox_tst_meshing_underside_most = face->block > zox_tst_meshing_underside_most ? face->block : zox_tst_meshing_underside_most;
}

void zox_tst_meshing_view_check(ecs* world) {
    int settled = 0;
    const int count = zox_tst_meshing_view_count(world, &settled);
    zox_tst_check(count, "no chunk meshes");
    zox_log("[tst] terrain_meshing_view: [%i] chunk meshes ([%s] meshing), [%u] chunks drawn", count,
        zox_chunks3_gpu_meshing ? "gpu" : "cpu", zox_drawn_chunks);
    if (zox_tst_meshing_view_underside()) {
        zox_tst_sf_underside_audit(world, zox_tst_meshing_underside_light);
        zox_log("[tst] underside light: [%i] faces, [%i] unlit, brightest block light [%i], internal faces [%i]",
            zox_tst_meshing_underside_faces, zox_tst_meshing_underside_unlit, zox_tst_meshing_underside_most,
            zox_tst_meshing_underside_internal);
        zox_tst_check(!zox_tst_meshing_underside_internal, "[%i] faces are hidden by both adjacent voxels' materials",
            zox_tst_meshing_underside_internal);
        if (zox_tst_sf_delaying()) {
            zox_tst_check(zox_tst_sf_delayed && zox_tst_sf_first_right_faces > 0,
                "the centre had no outer face before its delayed neighbour spawned");
        }
        zox_tst_check(zox_tst_meshing_underside_faces > 0, "no underside faces checked");
        zox_tst_check(zox_tst_meshing_underside_most > darklight + 100 &&
            zox_tst_meshing_underside_unlit < zox_tst_meshing_underside_faces,
            "the glow block did not light any underside face (brightest [%i])", zox_tst_meshing_underside_most);
    }
    int2 size;
    byte* pixels = zox_tst_load_ppm(zox_tst_path("terrain_meshing_view.ppm"), &size);
    zox_tst_check(pixels != NULL, "no terrain_meshing_view screenshot");
    if (pixels) {
        const byte* clear = zox_tst_ppm_pixel(pixels, size, 0, 0);
        int drawn = 0;
        for (int y = 0; y < size.y; y++) {
            for (int x = 0; x < size.x; x++) {
                drawn += zox_tst_pixel_difference(zox_tst_ppm_pixel(pixels, size, x, y), clear) > 12;
            }
        }
        zox_tst_check(drawn > size.x * size.y / 20, "the terrain views are blank [%i] drawn pixels", drawn);
        free(pixels);
    }
}

void zox_tsts_terrain_gpu_mesh(ecs* world) {
    (void) world;
    zox_tst_add("terrain_gpu_mesh", zox_tst_gpu_terrain_ready, zox_tst_gpu_terrain_check, 120);
    zox_tst_set_setup("terrain_gpu_mesh", zox_tst_gpu_terrain_setup, 1);
    zox_tst_add("terrain_meshing_view", zox_tst_meshing_view_ready, zox_tst_meshing_view_check, 120);
    zox_tst_set_setup("terrain_meshing_view", zox_tst_meshing_view_setup, 1);
    zox_tst_add("terrain_meshing_underside", zox_tst_meshing_view_ready, zox_tst_meshing_view_check, 120);
    zox_tst_set_setup("terrain_meshing_underside", zox_tst_meshing_view_setup, 1);
    zox_tst_set_game("terrain_meshing_underside");
    zox_tst_add("chunk_mesh_faces", zox_tst_meshing_view_ready, zox_tst_meshing_view_check, 120);
    zox_tst_set_setup("chunk_mesh_faces", zox_tst_meshing_view_setup, 1);
    zox_tst_add("terrain_meshing_depth5", zox_tst_meshing_view_ready, zox_tst_meshing_view_check, 120);
    zox_tst_set_setup("terrain_meshing_depth5", zox_tst_meshing_depth5_setup, 1);
}
