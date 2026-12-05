// tst: terrain_smoke, one textured block in a small chunk fixture, drawn in the centre of a camera
//  - no game, player, terrain streaming or generated land; a minimal chunk mesh check on every platform
//  - waits for the block's mesh to draw, then checks the screenshot isn't the camera's background
//  - liquid_smoke uses the same fixture for a full liquid block, its own texture and transparent renderer
//  - liquids_smoke places four in neighbouring chunks, checking per-mesh transforms and transparent ordering
extern byte nohud;
extern byte noskybox;
extern byte zox_disable_post_processing;
extern char zox_screenshot_request[256];
byte zox_tst_terrain_smoke_stage = 0;
entity zox_tst_terrain_smoke_chunk = 0;
entity zox_tst_terrain_smoke_camera = 0;
uint zox_tst_terrain_smoke_drawn = 0;
byte zox_tst_terrain_smoke_material = zox_block_material_solid;
byte zox_tst_terrain_smoke_count = 1;
const char* zox_tst_terrain_smoke_file = "terrain_smoke.ppm";

void zox_tst_terrain_smoke_setup() {
    noskybox = 1;
    zox_disable_post_processing = 1;
    zox_tst_chunks_y_min = 0;
    zox_tst_chunks_y_max = 0;
    zox_tst_terrain_smoke_material = zox_block_material_solid;
    zox_tst_terrain_smoke_count = 1;
    zox_tst_terrain_smoke_file = "terrain_smoke.ppm";
}

void zox_tst_liquid_smoke_setup() {
    zox_tst_terrain_smoke_setup();
    zox_tst_terrain_smoke_material = zox_block_material_liquid;
    zox_tst_terrain_smoke_count = 1;
    zox_tst_terrain_smoke_file = "liquid_smoke.ppm";
}

void zox_tst_liquids_smoke_setup() {
    zox_tst_liquid_smoke_setup();
    zox_tst_terrain_smoke_count = 4;
    zox_tst_terrain_smoke_file = "liquids_smoke.ppm";
}

byte zox_tst_terrain_smoke_ready(ecs* world) {
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    if (zox_tst_terrain_smoke_stage == 0) {
        apply_post_processing_setting(world, main_app, 0);
        const byte block = zox_tst_chunks_block(world, zox_tst_terrain_smoke_material, 0);
        zox_tst_check(block, "the realm has no block for the terrain smoke");
        if (!block) {
            return 1;
        }
        const int3 positions[4] = { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 0, 1 }, { 1, 0, 1 } };
        for (byte i = 0; i < zox_tst_terrain_smoke_count; i++) {
            zox_tst_terrain_smoke_chunk = zox_tst_chunk_at(world, positions[i]);
            VoxelNodeQueue* queue = zox_getm(zox_tst_terrain_smoke_chunk, VoxelNodeQueue);
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = block, .position = { 8, 8, 8 } });
        }
        zox_tst_terrain_smoke_stage = 1;
        return 0;
    }
    if (zox_tst_terrain_smoke_stage == 1) {
        zox_tst_waiting = "the block's mesh to finish";
        if (zox_tst_chunks_busy(world, zox_tst_chunks_parent)) {
            return 0;
        }
        float3 target = voxel_to_real_position((int3) { 8, 8, 8 }, 0.5f, 0.5f);
        float3 eye = float3_add(target, (float3) { 0, 0.25f, 2.0f });
        if (zox_tst_terrain_smoke_count > 1) {
            const entity terrain = zox_get_parent(world, zox_tst_terrain_smoke_chunk);
            const float scale = zox_getv(terrain, BlockScale);
            const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * scale;
            target = (float3) { chunk, 8.5f * scale, chunk };
            eye = float3_add(target, (float3) { 0, chunk, 2 * chunk });
        }
        zox_tst_terrain_smoke_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 60,
            viewport_grid_cell(0, 1, 1));
        zox_setv(zox_tst_terrain_smoke_camera, Color, ((color) { 20, 24, 32, 255 }));
        nohud = 1;
        const entity game_view = zox_get_link(world, main_cameras[0], RenderTextureLink);
        if (zox_valid(game_view)) {
            zox_setv(game_view, RenderDisabled, 1);
        }
        zox_tst_terrain_smoke_drawn = zox_drawn_chunks;
        zox_tst_terrain_smoke_stage = 2;
        return 0;
    }
    if (zox_tst_terrain_smoke_stage == 2) {
        zox_tst_waiting = "the camera and the block's mesh to draw";
        const entity camera = zox_tst_terrain_smoke_camera;
        const entity texture = zox_get_link(world, camera, RenderTextureLink);
        const byte direct = !zox_has(camera, RenderCamera) && !zox_valid(texture);
        const byte textured = zox_valid(texture) && zox_getv(texture, TextureGPULink) &&
            !zox_has(texture, RenderTextureDirty) && !zox_has(texture, Initialize) && !zox_has(texture, PreInitialize);
        zox_tst_progress(zox_drawn_chunks - zox_tst_terrain_smoke_drawn);
        if ((!direct && !textured) || zox_has(camera, Initialize) || zox_has(camera, PreInitialize) ||
            zox_drawn_chunks == zox_tst_terrain_smoke_drawn)
        {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(zox_tst_terrain_smoke_file));
        zox_tst_terrain_smoke_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the terrain smoke screenshot";
    return !zox_screenshot_request[0];
}

void zox_tst_terrain_smoke_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_terrain_smoke_stage == 3, "the block's mesh never drew");
    int2 size;
    byte* pixels = zox_tst_load_ppm(zox_tst_path(zox_tst_terrain_smoke_file), &size);
    zox_tst_check(pixels, "no %s screenshot", zox_tst_terrain_smoke_file);
    if (!pixels) {
        return;
    }
    const byte* clear = zox_tst_ppm_pixel(pixels, size, 0, 0);
    int drawn = 0;
    int centre = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            if (zox_tst_pixel_difference(zox_tst_ppm_pixel(pixels, size, x, y), clear) <= 12) {
                continue;
            }
            drawn++;
            if (abs(x - size.x / 2) <= size.x / 8 && abs(y - size.y / 2) <= size.y / 8) {
                centre++;
            }
        }
    }
    zox_log("[tst] terrain_smoke: [%i] drawn pixels, [%i] in the centre, view [%ix%i]", drawn, centre, size.x, size.y);
    zox_tst_check(drawn > 100, "the terrain smoke is blank or only background [%i]", drawn);
    if (zox_tst_terrain_smoke_count > 1) {
        zox_tst_check(drawn < size.x * size.y / 8, "four liquid blocks cover an oversized plane [%i]", drawn);
    } else {
        zox_tst_check(centre > 20, "the block isn't drawn in the centre [%i]", centre);
    }
    free(pixels);
}
