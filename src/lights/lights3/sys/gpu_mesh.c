// Gpu meshing of chunk meshes (doc/plans/gpu_meshing.md): a GpuMesh chunk mesh (zox_chunks3_gpu_meshing) is meshed
//  by a compute shader from its chunk's smooth grid (fun/smooth_grid.c), lit, its material's blocks only; the cpu's
//  mesh build and smooth lights skip it
//  - BuildMesh (voxels changed) or BuildMeshColors (lights changed): its grids are filled on worker threads
//      (GridVoxels, GridLights, after the light writers), then MeshDirty: uploaded and dispatched on the main thread, the
//      grids freed; its new faces draw from that frame
//  - its faces are counted on the cpu from its grid before it's dispatched (gpu_mesh_grid_faces), its room grown to fit
//      then: it never draws a mesh that overflowed (the faces that fit, then nothing till it was meshed again bigger)
//  - its count comes back without waiting (MeshFence): then it's MeshBuilt (a lod swap waits for that); over its
//      room (never, the cpu's count is the shader's rule) it grows and meshes again
//  - its borders share the CPU mesher's reduced-node and partial-face side tiles (smooth_grid_borders, fun/border.c)
//  - its terrain holds the compute program and the grid upload buffers (ComputeGPULink, GridGPULink), made on its first
//      mesh, on the main thread with the other gpu uploads; no compute (ES 3.0): its meshes go back to the cpu
//  - chunk_gpu_render_system draws opaque meshes in parallel; chunk_gpu_transparent_render_system draws liquids after
//    them, far to near and blended, from the same compute output (texture, light and fog)
//  - tst terrain_gpu_mesh, water_block, water_flow, water_border

uint zox_chunk_gpu_meshes_grown = 0;   // meshes that didn't fit their room, meshed again (tests)
// shown meshes, already lit, whose lights were baked while the lights round them settled (cleared for a finer lod,
//  flooding): drawn dark, then lit (a dark flash as lods got finer); none while they wait (tst lod_light_flash)
uint zox_chunk_gpu_meshes_baked_dark = 0;
#define zox_chunk_gpu_mesh_budget_ms 1.5     // main thread, uploads and dispatches
#define zox_chunk_gpu_grid_budget_ms 3.0     // a worker thread's, filling grids (as chunk sides)
#define zox_chunk_gpu_grid_bytes ((octree_size(smooth_grid_depth_max) + 2) * (octree_size(smooth_grid_depth_max) + 2) * \
    (octree_size(smooth_grid_depth_max) + 2))

#ifdef zox_tests
struct {
    spinlock lock;
    double setup_ms, fill_ms, borders_ms, pack_ms;
    double setup_max, fill_max, borders_max, pack_max;
    double fetch_ms, settle_ms, blocks_ms, depths_ms;
    double fetch_max, settle_max, blocks_max, depths_max;
} zox_tst_gpu_grid_stats;

static void zox_tst_gpu_grid_record(double setup, double fill, double borders, double pack, double fetch, double settle,
    double blocks, double depths)
{
    spin_lock(&zox_tst_gpu_grid_stats.lock);
    zox_tst_gpu_grid_stats.setup_ms += setup;
    zox_tst_gpu_grid_stats.fill_ms += fill;
    zox_tst_gpu_grid_stats.borders_ms += borders;
    zox_tst_gpu_grid_stats.pack_ms += pack;
    zox_tst_gpu_grid_stats.setup_max = float_max(zox_tst_gpu_grid_stats.setup_max, setup);
    zox_tst_gpu_grid_stats.fill_max = float_max(zox_tst_gpu_grid_stats.fill_max, fill);
    zox_tst_gpu_grid_stats.borders_max = float_max(zox_tst_gpu_grid_stats.borders_max, borders);
    zox_tst_gpu_grid_stats.pack_max = float_max(zox_tst_gpu_grid_stats.pack_max, pack);
    zox_tst_gpu_grid_stats.fetch_ms += fetch;
    zox_tst_gpu_grid_stats.settle_ms += settle;
    zox_tst_gpu_grid_stats.blocks_ms += blocks;
    zox_tst_gpu_grid_stats.depths_ms += depths;
    zox_tst_gpu_grid_stats.fetch_max = float_max(zox_tst_gpu_grid_stats.fetch_max, fetch);
    zox_tst_gpu_grid_stats.settle_max = float_max(zox_tst_gpu_grid_stats.settle_max, settle);
    zox_tst_gpu_grid_stats.blocks_max = float_max(zox_tst_gpu_grid_stats.blocks_max, blocks);
    zox_tst_gpu_grid_stats.depths_max = float_max(zox_tst_gpu_grid_stats.depths_max, depths);
    spin_unlock(&zox_tst_gpu_grid_stats.lock);
}
#endif

// a mesher for one mesh: its terrain's program and grid buffers (ComputeGPULink, GridGPULink), the mesh's outputs
static inline GpuMesher chunk_gpu_mesher(guint program, guint2 grid, guint2 mesh, guint lights, guint uvs, guint2 command, uint room, ulong fence) {
    GpuMesher mesher;
    memset(&mesher, 0, sizeof(GpuMesher));
    memset(mesher.drawn, 255, sizeof(mesher.drawn));
    memset(mesher.hides, 255, sizeof(mesher.hides));
    mesher.program = program;
    mesher.voxels = grid.x;
    mesher.lights = grid.y;
    mesher.indices = mesh.x;
    mesher.vertices = mesh.y;
    mesher.vertex_lights = lights;
    mesher.light_stride = 2;    // the sky's corners then blocks' (the draw's face_lighting.x and .y)
    mesher.vertex_uvs = uvs;
    mesher.command = command.x;
    mesher.count = command.y;
    mesher.max_faces = room;
    mesher.fence = fence;
    mesher.edge_faces = 1;
    return mesher;
}

// a tilemap's uvs on the gpu (its TilemapUVsGPULink, written in place), 0 while it generates
static inline guint chunk_gpu_tilemap_uvs(ecs* world, entity tilemap) {
    if (!zox_valid(tilemap) || !zox_has(tilemap, TilemapUVs) || zox_getv(tilemap, GenerateTexture)) {
        return 0;
    }
    if (!zox_has(tilemap, TilemapUVsGPULink)) {
        return 0;
    }
    if (zox_getv(tilemap, TilemapUVsGPULink)) {
        return zox_getv(tilemap, TilemapUVsGPULink);
    }
    const TilemapUVs* uvs = zox_get(tilemap, TilemapUVs);
    if (!uvs->value || !uvs->length) {
        return 0;
    }
    const guint buffer = zox_gpu_storage_buffer(uvs->length * sizeof(float2), uvs->value);
    zox_get_mut(tilemap, TilemapUVsGPULink)->value = buffer;
    return buffer;
}

// a terrain's compute program and grid buffers, made if it has none, with its draw program (MaterialGPULink: made
//  here, before any draw, so the draw only reads), 0 without compute
//  - written in place (its prefab holds them): set as new components on a new terrain, its first program was lost
//    and made again, the first one leaked (tst gpu_restore_game)
static inline guint chunk_gpu_terrain(ecs* world, entity terrain, guint2* grid) {
    guint program = zox_has(terrain, ComputeGPULink) ? zox_getv(terrain, ComputeGPULink) : 0;
    if (program) {
        *grid = zox_getv(terrain, GridGPULink);
        return program;
    }
    if (!zox_gpu_compute_supported() || !(program = zox_gpu_compute_program(zox_gpu_mesh_source))) {
        zox_logw("[gpu meshing] no compute shaders (OpenGL ES 3.1+ or OpenGL 4.3+), chunks mesh on the cpu");
        return 0;
    }
    *grid = (guint2) { zox_gpu_storage_buffer(zox_chunk_gpu_grid_bytes, NULL), zox_gpu_storage_buffer(zox_chunk_gpu_grid_bytes, NULL) };
    zox_get_mut(terrain, ComputeGPULink)->value = program;
    zox_get_mut(terrain, GridGPULink)->value = *grid;
    zox_setv(terrain, MaterialGPULink, gpu_mesh_textured_program());
    return program;
}

// its neighbours' voxels at the depth they draw (chunk_drawn_depth): a face against voxels a coarser lod doesn't
//  show was a hole where lods met (tst stream_seams); the 6 beside it its faces meet as cpu sides do
//  (chunk_border_depth: the depth each shows, smooth_grid_borders); a prepared mesh's six MeshBorderDepths override the
//  face neighbours' states, while edge and corner neighbours keep their drawn depths for lighting
static inline void smooth_grid_drawn_depths(ecs* world, smooth_grid* grid, const entity* nearby_chunks, entity mesh) {
    grid->use_neighbor_depths = 1;
    const MeshBorderDepths* planned = zox_valid(mesh) && zox_has(mesh, MeshBorderDepths) ? zox_get(mesh, MeshBorderDepths) : NULL;
    // what it read beside it (MeshBuiltBorder, sys/border_heal.c)
    MeshBuiltBorder* built = zox_valid(mesh) && zox_has(mesh, MeshBuiltBorder) ? zox_get_mut(mesh, MeshBuiltBorder) : NULL;
    if (built) {
        memset(built->value, chunk_side_open, sizeof(built->value));
    }
    for (byte j = 0; j < 27; j++) {
        const entity chunk = nearby_chunks[j];
        if (j == OCTREE_INDEX(0, 0, 0) || !zox_valid(chunk)) {
            grid->voxel_depths[j] = 0;
            continue;
        }
        const byte3 o = { j % 3, (j / 3) % 3, j / 9 };
        const byte beside = (o.x != 1) + (o.y != 1) + (o.z != 1) == 1;
        const byte d = o.x != 1 ? direction_left + (o.x == 2) : o.y != 1 ? direction_down + (o.y == 2) :
            direction_back + (o.z == 2);
        grid->voxel_depths[j] = beside ? (planned ? planned->value[d] : chunk_border_depth(world, chunk)) :
            chunk_drawn_depth(world, chunk);
        if (beside && built) {
            built->value[d] = grid->voxel_depths[j];
        }
    }
}

// fills the meshes with tag (BuildMesh or BuildMeshColors): their chunk's voxels and lights at their depth with a voxel
//  of border from the 26 around it (worker threads, reading the octrees as smooth lights does), then MeshDirty
static inline void chunk_gpu_grid_fill(iter* it, entity tag) {
    zox_sys_budget(chunk_gpu_grid, zox_chunk_gpu_grid_budget_ms);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDepth);
    zox_sys_out(GridVoxels);
    zox_sys_out(GridLights);
    zox_sys_out(GridPresent);
    zox_sys_out(GridLightsPresent);
    zox_sys_out(GridBorderSamples);
    // what hides a mesh's faces, by voxel (its material's, block_material_hides), for borders with finer lods
    entity manager_cached = 0;
    byte material_cached = 255;
    byte materials[256];
    byte hides[256];
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDepth, depth);
        zox_sys_o(GridVoxels, voxels);
        zox_sys_o(GridLights, lights);
        zox_sys_o(GridPresent, present);
        zox_sys_o(GridLightsPresent, lights_present);
        zox_sys_o(GridBorderSamples, border_samples);
        if (zox_sys_budget_spent(chunk_gpu_grid)) {
            break;
        }
        const entity material = zox_get_parent(world, e);
        const entity chunk = zox_valid(material) ? zox_get_parent(world, material) : 0;
        if (!zox_valid(chunk) || depth->value > zox_getv(chunk, NodeDepth) || depth->value > smooth_grid_depth_max) {
            continue;
        }
        entity nearby_chunks[27];
        fetch_nearby_chunks(world, chunk, zox_get(chunk, ChunkNeighbors)->value, nearby_chunks);
        zox_sys_budget_start(chunk_gpu_grid);
#ifdef zox_tests
        const double setup_start = get_time_ms();
#endif
        const LightOctree* nearby_lights[27];
        const VoxelNode* nearby_voxels[27];
        spinlock* lights_locks[27];
        spinlock* voxels_locks[27];
        fetch_nearby_lights(world, nearby_chunks, nearby_lights, lights_locks);
        fetch_nearby_voxels(world, nearby_chunks, nearby_voxels, voxels_locks);
#ifdef zox_tests
        const double fetch_end = get_time_ms();
#endif
        // A hidden replacement and a first mesh sample only settled neighbour lights.
        if (chunk_grid_lights_settling(world, nearby_chunks)) {
            zox_sys_budget_end(chunk_gpu_grid);
            continue;
        }
#ifdef zox_tests
        const double blocks_start = get_time_ms();
#endif
        smooth_grid grid = { 0 };
        const LightOctree* block_lights[27];
        fetch_nearby_block_lights(world, nearby_chunks, block_lights);
#ifdef zox_tests
        const double depths_start = get_time_ms();
#endif
        grid.block_lights = block_lights;
        grid.block_apart = 1;   // blocks' light after the sky's in its GridLights (gpu_mesh_grid's blocks)
        smooth_grid_drawn_depths(world, &grid, nearby_chunks, e);
#ifdef zox_tests
        const double fill_start = get_time_ms();
#endif
        const byte filled = smooth_grid_fill(&grid, nearby_lights, lights_locks, nearby_voxels, voxels_locks, depth->value);
#ifdef zox_tests
        const double borders_start = get_time_ms();
#endif
        if (filled) {
            // voxels drawn by entities of their own (chunks3 fun/drawn.c), the 27's
            const int size = octree_size(depth->value);
            for (sbyte z = -1; z <= 1; z++)
            for (sbyte y = -1; y <= 1; y++)
            for (sbyte x = -1; x <= 1; x++) {
                voxel_grid_hide_drawn(world, nearby_chunks[OCTREE_INDEX(x, y, z)], (int3) { x * size + 1, y * size + 1,
                    z * size + 1 }, depth->value, grid.voxels, grid.length);
            }
            const entity manager = zox_get_link(world, chunk, BlockManagerLink);
            const byte block_material = zox_getv(material, BlockMaterial);
            if (manager != manager_cached || block_material != material_cached) {
                if (manager != manager_cached) {
                    get_block_materials(world, manager, materials);
                }
                manager_cached = manager;
                material_cached = block_material;
                hides[0] = 0;
                for (int v = 1; v < 256; v++) {
                    hides[v] = block_material_hides(materials[v], block_material);
                }
            }
            smooth_grid_borders(&grid, nearby_voxels, voxels_locks, depth->value, hides);
            smooth_grid_keep_border(&grid, border_samples, lights_present->value);
#ifdef zox_tests
            const double pack_start = get_time_ms();
#endif
            const int cells = gpu_mesh_grid_bytes(depth->value);
            resize_GridVoxels(voxels, voxel_border_grid_bytes(cells, &grid.borders));
            resize_GridLights(lights, grid.block ? cells * 2 : cells);
            if (voxels->value && lights->value) {
                voxel_border_pack(voxels->value, grid.voxels, cells, &grid.borders);
                memcpy(lights->value, grid.lights, cells);
                if (grid.block) {
                    memcpy(lights->value + cells, grid.block, cells);
                }
            }
            present->value = lights_present->value = 0;
            for (byte j = 0; j < 27; j++) {
                present->value |= (uint) grid.voxels_present[j] << j;
                lights_present->value |= (uint) grid.present[j] << j;
            }
            if (grid.borders.length) present->value |= voxel_border_present;
            free(grid.borders.samples);
#ifdef zox_tests
            const double pack_end = get_time_ms();
            zox_tst_gpu_grid_record(fill_start - setup_start, borders_start - fill_start, pack_start - borders_start,
                pack_end - pack_start, fetch_end - setup_start, blocks_start - fetch_end, depths_start - blocks_start,
                fill_start - depths_start);
#endif
            zox_remove_id(e, tag);
            if (tag == zox_id(BuildMesh) && zox_has(e, BuildMeshColors)) {
                zox_remove(e, BuildMeshColors);
            }
            zox_add(e, MeshDirty);
        }
        free(grid.lights);
        free(grid.block);
        zox_sys_budget_end(chunk_gpu_grid);
    }
}

// NOTE: Fills a gpu chunk mesh's grids when its voxels change
void chunk_gpu_grid_system(iter* it) {
    zox_sys_on_begin();
    chunk_gpu_grid_fill(it, zox_id(BuildMesh));
    zox_sys_on_end();
} zoxd_system(chunk_gpu_grid_system);

// NOTE: Fills a gpu chunk mesh's grids again when its lights change
void chunk_gpu_relight_system(iter* it) {
    zox_sys_on_begin();
    chunk_gpu_grid_fill(it, zox_id(BuildMeshColors));
    zox_sys_on_end();
} zoxd_system(chunk_gpu_relight_system);

#ifdef zox_tests
static void (*test_gpu_chunk_dispatched)(ecs*, entity, entity, byte, const byte*);

// Snapshot the grid generation behind the command dispatched now; visible gpu meshes read that command this frame.
static void capture_test_gpu_mesh_border(ecs* world, entity e, byte depth, const byte* grid) {
    if (!zox_test_capture_mesh_border || !zox_has(e, TestMeshBorder)) {
        return;
    }
    const int size = octree_size(depth);
    TestMeshBorder* border = zox_get_mut(e, TestMeshBorder);
    resize_TestMeshBorder(border, 6 * size * size);
    if (border->length != 6 * size * size) {
        return;
    }
    for (byte d = 0; d < 6; d++) {
        const int axis = d / 2, a = axis == 0 ? 1 : 0, b = axis == 2 ? 1 : 2;
        int p[3] = { 0, 0, 0 };
        p[axis] = d % 2 ? size - 1 : 0;
        for (int u = 0; u < size; u++) for (int v = 0; v < size; v++) {
            p[a] = u;
            p[b] = v;
            border->value[(d * size + u) * size + v] = grid[voxel_grid_index(size + 2, p[0], p[1], p[2])];
        }
    }
}
#if defined(zox_opengl) && defined(zox_windows)
static void (*test_chunk_draw)(entity, entity, entity, byte, float);
#endif
#endif

// NOTE: Meshes a gpu chunk mesh from its grids (MeshDirty: filled), uploads and dispatches them, then frees them;
//  main thread, with the other gpu uploads, within a budget a frame
void chunk_gpu_mesh_system(iter* it) {
    // the gpu let go of (android's background): nothing's made till it's restored (fun/gpu_restore.c)
    if (did_dispose_resources) {
        return;
    }
    zox_sys_on_begin();
    zox_sys_budget(chunk_gpu_mesh, zox_chunk_gpu_mesh_budget_ms);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDepth);
    zox_sys_in(MeshGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_in(UvsGPULink);
    zox_sys_out(GridVoxels);
    zox_sys_out(GridLights);
    zox_sys_in(GridPresent);
    zox_sys_in(GridLightsPresent);
    zox_sys_out(MeshCommandGPULink);
    zox_sys_out(MeshFaceRoom);
    zox_sys_out(MeshFence);
    entity terrain_cached = 0;
    entity tilemap_cached = 0;
    guint tilemap_uvs = 0;
    guint program = 0;
    guint2 grid_buffers = guint2_zero;
    entity manager_cached = 0;
    entity solidity_manager = 0;
    byte materials[256];
    byte heights[255];
    byte solidity[zox_light_solidity_length];
    memset(solidity, 1, zox_light_solidity_length);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDepth, depth);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(ColorsGPULink, lights);
        zox_sys_i(UvsGPULink, uvs);
        zox_sys_o(GridVoxels, grid_voxels);
        zox_sys_o(GridLights, grid_lights);
        zox_sys_i(GridPresent, present);
        zox_sys_i(GridLightsPresent, lights_present);
        zox_sys_o(MeshCommandGPULink, command);
        zox_sys_o(MeshFaceRoom, room);
        zox_sys_o(MeshFence, fence);
        if (zox_sys_budget_spent(chunk_gpu_mesh)) {
            break;
        }
        const entity material = zox_get_parent(world, e);
        const entity chunk = zox_valid(material) ? zox_get_parent(world, material) : 0;
        const entity terrain = zox_valid(chunk) ? zox_get_parent(world, chunk) : 0;
        const uint cells = gpu_mesh_grid_bytes(depth->value);
        uint expected_bytes = cells;
        if (present->value & voxel_border_present) {
            if (grid_voxels->length < (int)(cells + 7 * sizeof(uint))) continue;
            memcpy(&expected_bytes, grid_voxels->value + cells, sizeof(uint));
        }
        if (!zox_valid(terrain) || grid_voxels->length != (int)expected_bytes) {
            continue;
        }
        if (terrain != terrain_cached) {
            terrain_cached = terrain;
            program = chunk_gpu_terrain(world, terrain, &grid_buffers);
        }
        if (!program) {
            // back to the cpu, its BuildMesh builds it there
            zox_remove(e, GpuMesh);
            zox_remove(e, MeshDirty);
            zox_add(e, BuildMesh);
            continue;
        }
        // its buffers are made by initialize_mesh_system and initialize_mesh_colors_system
        if (!mesh->value.x || !mesh->value.y || !lights->value || !uvs->value) {
            continue;
        }
        // its tilemap's uvs, it waits while that generates (as the cpu build does)
        const entity tilemap = zox_get_link(world, chunk, Tilemap);
        if (tilemap != tilemap_cached) {
            tilemap_cached = tilemap;
            tilemap_uvs = chunk_gpu_tilemap_uvs(world, tilemap);
        }
        if (!tilemap_uvs) {
            continue;
        }
        zox_sys_budget_start(chunk_gpu_mesh);
        if (!command->value.x) {
            command->value = (guint2) {
                zox_gpu_storage_buffer(sizeof(zox_gpu_mesh_command_reset), zox_gpu_mesh_command_reset),
                zox_gpu_storage_buffer_read(sizeof(uint), &zox_gpu_mesh_count_reset) };
        }
        GpuMesher mesher = chunk_gpu_mesher(program, grid_buffers, mesh->value, lights->value, uvs->value, command->value, room->value, fence->value);
        gpu_mesher_set_uvs(&mesher, tilemap_uvs);
        const byte block_material = zox_getv(material, BlockMaterial);
        if (block_material_liquid(block_material)) {
            gpu_mesher_set_whole_texture(&mesher);
        }
        const entity manager = zox_get_link(world, chunk, BlockManagerLink);
        if (manager != manager_cached) {
            manager_cached = manager;
            get_block_materials(world, manager, materials);
            get_block_heights(world, manager, heights);
        }
        gpu_mesher_set_heights(&mesher, heights);
        update_light_solidity(world, manager, &solidity_manager, solidity);
        gpu_mesher_set_material(&mesher, materials, block_material);
        mesher.edge_faces = 0;
        // Visible meshes pre-count exactly. Hidden prepared meshes use their existing room; the GPU count grows and
        // redispatches them before publication if their new faces don't fit. Vulkan needs room for at least one voxel.
        const entity active = zox_get_link(world, material, ActiveMesh);
        const byte hidden = zox_valid(active) && active != e &&
            (zox_has(e, Disabled) || zox_get_link(world, material, PreparingMesh) == e);
        uint faces = 0;
        if (!hidden || room->value < 6) {
            faces = gpu_mesh_grid_faces(&mesher, grid_voxels->value, depth->value, present->value);
        }
        if (faces > room->value || room->value < 6) {
            gpu_mesher_grow(&mesher, faces > 6 ? faces : 6);
            room->value = mesher.max_faces;
        }
        const GpuMeshLighting lighting = gpu_mesh_lighting(solidity);
        const byte lit = zox_lighting && grid_lights->value;
        mesher.blocks = grid_lights->length >= 2 * (int) gpu_mesh_grid_bytes(depth->value);
        gpu_mesh_grid(&mesher, grid_voxels->value, lit ? grid_lights->value : NULL, depth->value, present->value,
            lights_present->value, lit ? &lighting : NULL);
        fence->value = mesher.fence;
#ifdef zox_tests
        capture_test_gpu_mesh_border(world, e, depth->value, grid_voxels->value);
        if (test_gpu_chunk_dispatched) {
            test_gpu_chunk_dispatched(world, chunk, e, depth->value, grid_voxels->value);
        }
#endif
        resize_GridVoxels(grid_voxels, 0);
        resize_GridLights(grid_lights, 0);
        zox_remove(e, MeshDirty);
        zox_sys_budget_end(chunk_gpu_mesh);
    }
    zox_sys_on_end();
} zoxd_system(chunk_gpu_mesh_system);

// NOTE: Reads a gpu mesh's face count once the gpu's done (never waits): grows and meshes again if it didn't fit,
//  else it's built, its vertex array made the first time (VaoGPULink: before any draw, so the draw only reads)
void chunk_gpu_mesh_count_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MeshGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_in(UvsGPULink);
    zox_sys_in(MeshCommandGPULink);
    zox_sys_out(MeshFaceRoom);
    zox_sys_out(MeshFence);
    zox_sys_out(MeshRenderCount);
    zox_sys_out(VaoGPULink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(ColorsGPULink, lights);
        zox_sys_i(UvsGPULink, uvs);
        zox_sys_i(MeshCommandGPULink, command);
        zox_sys_o(MeshFaceRoom, room);
        zox_sys_o(MeshFence, fence);
        zox_sys_o(MeshRenderCount, count);
        zox_sys_o(VaoGPULink, vao);
        if (!fence->value) {
            continue;
        }
        GpuMesher mesher = chunk_gpu_mesher(0, guint2_zero, mesh->value, lights->value, uvs->value, command->value, room->value, fence->value);
        uint faces = 0;
        if (!gpu_mesher_counted(&mesher, &faces)) {
            continue;
        }
        fence->value = 0;
        if (gpu_mesher_grow(&mesher, faces)) {
            room->value = mesher.max_faces;
            count->value = 0;
            zox_chunk_gpu_meshes_grown++;
            zox_add(e, BuildMesh);
            continue;
        }
        count->value = faces * 6;
        if (!vao->value) {
            vao->value = zox_gpu_storage_mesh_vao(mesh->value.y, mesh->value.x, 0, lights->value, 1, uvs->value, 2, 1);
        }
        // built and lit: its lights are written with its faces
        if (!zox_has(e, MeshBuilt)) {
            zox_add(e, MeshBuilt);
        }
        if (!zox_has(e, MeshColorsBuilt)) {
            zox_add(e, MeshColorsBuilt);
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk_gpu_mesh_count_system);

// Draws gpu chunk meshes straight from their buffers (an indirect draw's own index count). Opaque terrain records in
// parallel; liquids draw on the main thread, far to near and blended, with their own texture and both faces showing.
static inline uint chunk_gpu_render_meshes(iter* it, byte transparent) {
    zox_sys_world();
    camera_filtering_begin();
    zox_sys_begin();
    zox_sys_in(RenderDisabled);
    zox_sys_in(RenderDepth);
    zox_sys_in(TransformMatrix);
    zox_sys_in(MeshCommandGPULink);
    zox_sys_in(MeshRenderCount);
    zox_sys_in(VaoGPULink);
    uint drawn = 0;
    int order[it->count];
    if (transparent) {
        render_chunk_order(TransformMatrix_, it->count, 1, order);
        zox_gpu_enable_blend();
        zox_gpu_disable_culling();
    }
    entity terrain_cached = 0;
    entity tilemap_cached = 0;
    entity manager_cached = 0;
    guint program = 0;
    byte terrain_depth = 0;
    float terrain_scale = 1;
    for (int n = 0; n < it->count; n++) {
        const int i = transparent ? order[n] : n;
        zox_sys_e();
        zox_sys_i(RenderDisabled, disabled);
        zox_sys_i(RenderDepth, depth);
        zox_sys_i(TransformMatrix, matrix);
        zox_sys_i(MeshCommandGPULink, command);
        zox_sys_i(MeshRenderCount, count);
        zox_sys_i(VaoGPULink, vao);
        // built once (its count's read, its vertex array made): a mesh meshed again draws its new faces from then
        if (disabled->value || !count->value || !vao->value) {
            continue;
        }
        camera_filtering_check();
        const entity material = zox_get_parent(world, e);
        const entity chunk = zox_valid(material) ? zox_get_parent(world, material) : 0;
        const entity terrain = zox_valid(chunk) ? zox_get_parent(world, chunk) : 0;
        if (!zox_valid(terrain)) {
            continue;
        }
        if (terrain != terrain_cached) {
            terrain_cached = terrain;
            manager_cached = 0;     // its program's glows set again
            program = zox_has(terrain, MaterialGPULink) ? zox_getv(terrain, MaterialGPULink) : 0;
            terrain_depth = zox_getv(terrain, NodeDepth);
            terrain_scale = zox_getv(terrain, BlockScale);
            if (program) {
                zox_gpu_material(program);
                zox_gpu_program_float4(program, "shading", (float4) { 1, 0, 0, 0 });
            }
        }
        if (!program) {
            continue;
        }
        // each voxel value's glow (BlockGlow), the shader's glows
        const entity manager = zox_get_link(world, chunk, BlockManagerLink);
        if (manager != manager_cached) {
            manager_cached = manager;
            byte table[256];
            get_block_glows(world, manager, table);
            float4 glows[64];
            for (int g = 0; g < 64; g++) {
                glows[g] = (float4) { table[g * 4] / 255.0f, table[g * 4 + 1] / 255.0f, table[g * 4 + 2] / 255.0f,
                    table[g * 4 + 3] / 255.0f };
            }
            zox_gpu_program_float4_array(program, "glows", glows, 64);
        }
        const entity own = transparent ? zox_get_link(world, e, MeshTextureLink) : 0;
        const entity tilemap = zox_valid(own) ? own : zox_get_link(world, e, MaterialLink);
        if (tilemap != tilemap_cached) {
            tilemap_cached = tilemap;
            const guint texture = zox_valid(tilemap) && zox_has(tilemap, TextureGPULink) ? zox_getv(tilemap, TextureGPULink) : 0;
            zox_gpu_bind_texture(texture);
        }
        const float scale = get_chunk_scale(depth->value, terrain_depth, terrain_scale);
        const float4x4 mvp = float4x4_multiply(matrix->value, render_camera_matrix);
        zox_gpu_program_float4x4(program, "mvp_matrix", mvp);
        zox_gpu_program_float4(program, "transform", (float4) { 0, 0, 0, scale });
        zox_gpu_draw_indirect(vao->value, command->value.x, count->value);
#if defined(zox_tests) && defined(zox_opengl) && defined(zox_windows)
        if (test_chunk_draw) {
            test_chunk_draw(renderer_camera, chunk, e, depth->value, scale);
        }
#endif
        __atomic_add_fetch(&zox_drawn_chunks, 1, __ATOMIC_RELAXED);
        drawn++;
    }
    if (program) {
        zox_gpu_reset_texture();
        zox_disable_material();
    }
    if (transparent) {
        zox_gpu_disable_blend();
        zox_gpu_enable_culling();
    }
    return drawn;
}

void chunk_gpu_render_system(iter* it) {
    zox_sys_on_begin();
    process_count += chunk_gpu_render_meshes(it, 0);
    zox_sys_on_end();
} zoxd_system(chunk_gpu_render_system);

void chunk_gpu_transparent_render_system(iter* it) {
    zox_sys_on_begin();
    process_count += chunk_gpu_render_meshes(it, 1);
    zox_sys_on_end();
} zoxd_system(chunk_gpu_transparent_render_system);
