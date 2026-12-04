// tst: terrain_playtest, a scripted free-roam playtest through the real game, for console-driven visual verification
//  - spawns a player normally, releases its camera, then moves around and below that terrain
//  - saves surface, settled, roaming and underside captures, including the first stale underside frame; inspect them
//  - audits every drawn underside border for 120 frames: a one-frame stale solid mesh still fails, even mid lod swap
//  - run visible on the real gpu: bash bsh/game_tests/run.sh terrain_playtest --vulkan --gpu --visible
extern byte nohud;
extern char zox_screenshot_request[256];
void set_camera_free(ecs* world, entity camera);
byte zox_tst_terrain_playtest_stage = 0;
double zox_tst_tp_time = 0;
float3 zox_tst_tp_origin = float3_zero;
float zox_tst_tp_span = 8;
entity zox_tst_tp_camera = 0;
zox_tst_seam_result zox_tst_tp_underside = { 0 };
int zox_tst_tp_underside_frames = 0;
int zox_tst_tp_underside_bad_frames = 0;
byte zox_tst_tp_underside_stale_captured = 0;
uint zox_tst_tp_underside_drawn = 0;

static inline void zox_tst_tp_audit(ecs* world, entity character, zox_tst_seam_result* result) {
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const float scale = zox_getv(terrain, BlockScale);
    const int3 block = real_position_to_block_position(zox_getv(zox_tst_tp_camera, Position3D), scale);
    const int3 center = block_position_to_chunk_position(block, zox_getv(terrain, NodeDepth));
    const ChunkLinks* links = zox_get(terrain, ChunkLinks);
    zox_tst_seam_reset();
    for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
        const int3 pos = int3_add(center, (int3) { x, y, z });
        const entity chunk = int3_hashmap_get(links->value, pos);
        if (zox_valid(chunk)) zox_tst_seam_slot(chunk)->candidate = 1;
    }
    zox_tst_seam_check(world, terrain, 1, result);
    zox_tst_seam_reset();
}

static inline void zox_tst_tp_photo(const char* file) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(file));
}

byte zox_tst_terrain_playtest_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        zox_tst_waiting = "the game to start and the player to spawn";
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    if (!zox_valid(character)) {
        zox_tst_waiting = "the player to spawn into the real game";
        return 0;
    }
    const double elapsed = zox_current_time - zox_tst_tp_time;
    zox_tst_progress(zox_tst_terrain_playtest_stage * 1000 + elapsed);
    if (zox_screenshot_request[0]) {
        zox_tst_waiting = "the current playtest screenshot";
        return 0;
    }
    if (zox_tst_terrain_playtest_stage == 0) {
        zox_tst_tp_camera = zox_get_link(world, character, CameraLink);
        if (!zox_valid(zox_tst_tp_camera)) {
            return 0;
        }
        const entity terrain = zox_get_link(world, character, TerrainLink);
        zox_tst_tp_span = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
        zox_tst_tp_origin = zox_getv(zox_tst_tp_camera, Position3D);
        nohud = 1;
        zox_tst_tp_time = zox_current_time;
        zox_tst_terrain_playtest_stage = 1;
        return 0;
    }
    if (zox_tst_terrain_playtest_stage == 1) {
        zox_tst_waiting = "the spawned view to settle";
        if (elapsed < 2) return 0;
        const entity terrain = zox_get_link(world, character, TerrainLink);
        const float scale = zox_getv(terrain, BlockScale);
        const float3 eye = zox_getv(zox_tst_tp_camera, Position3D);
        const int3 block = real_position_to_block_position(eye, scale);
        const byte depth = zox_getv(terrain, NodeDepth);
        const int3 cp = block_position_to_chunk_position(block, depth);
        const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, cp);
        const int size = 1 << depth;
        const byte3 p = {block.x - cp.x*size, block.y - cp.y*size, block.z - cp.z*size};
        if (zox_valid(chunk) && zox_has(chunk, VoxelNode) && zox_has(chunk, LightOctree)) {
            zox_log("[tst] surface camera [%f %f %f] voxel [%i] sky light [%i] busy [%i]",
                eye.x, eye.y, eye.z, getv_VoxelNode(zox_get(chunk, VoxelNode), depth, p),
                getv_LightOctree(zox_get(chunk, LightOctree), depth, p), zox_tst_terrain_busy(world, terrain));
        }
        zox_tst_tp_photo("surface.ppm");
        zox_tst_terrain_playtest_stage = 2;
        return 0;
    }
    if (zox_tst_terrain_playtest_stage == 2) {
        zox_tst_waiting = "the spawned terrain meshes and lighting to settle";
        const entity terrain = zox_get_link(world, character, TerrainLink);
        if (zox_tst_terrain_busy(world, terrain)) return 0;
        zox_tst_seam_result faces = { 0 };
        zox_tst_tp_audit(world, character, &faces);
        zox_log("[tst] spawn borders [%i] missing [%i] hidden [%i]", faces.pairs, faces.missing, faces.extra);
        zox_tst_check(faces.pairs > 0, "no settled borders around spawn");
        zox_tst_check(!faces.missing && !faces.extra, "spawn borders missing [%i] hidden [%i]", faces.missing, faces.extra);
        zox_tst_tp_photo("settled.ppm");
        zox_tst_terrain_playtest_stage = 8;
        return 0;
    }
    if (zox_tst_terrain_playtest_stage == 8) {
        zox_tst_tp_origin = zox_getv(zox_tst_tp_camera, Position3D);
        set_camera_free(world, zox_tst_tp_camera);
        zox_setv(zox_tst_tp_camera, CameraState, zox_camera_state_free);
        zox_tst_tp_time = zox_current_time;
        zox_tst_terrain_playtest_stage = 3;
        return 0;
    }
    if (zox_tst_terrain_playtest_stage == 3) {
        zox_tst_waiting = "the free-roam camera to circle the terrain";
        const float angle = elapsed * 0.8f;
        const float3 eye = float3_add(zox_tst_tp_origin, (float3) { cosf(angle) * zox_tst_tp_span * 0.4f, 0,
            sinf(angle) * zox_tst_tp_span * 0.4f });
        zox_setv(zox_tst_tp_camera, Position3D, eye);
        zox_setv(zox_tst_tp_camera, Rotation3D, camera_look_at(eye, zox_tst_tp_origin));
        if (elapsed < 4) return 0;
        zox_tst_tp_photo("roaming.ppm");
        zox_tst_terrain_playtest_stage = 4;
        return 0;
    }
    if (zox_tst_terrain_playtest_stage == 4) {
        zox_tst_tp_time = zox_current_time;
        zox_tst_terrain_playtest_stage = 5;
        return 0;
    }
    if (zox_tst_terrain_playtest_stage == 5) {
        zox_tst_waiting = "120 drawn underside frames without stale meshes";
        const float3 eye = float3_add(zox_tst_tp_origin, (float3) { 0, -zox_tst_tp_span, 0 });
        zox_setv(zox_tst_tp_camera, Position3D, eye);
        zox_setv(zox_tst_tp_camera, Rotation3D, camera_look_at(eye, zox_tst_tp_origin));
        const uint drawn = zox_drawn_chunks;
        if (drawn == zox_tst_tp_underside_drawn) return 0;
        zox_tst_seam_result faces = { 0 };
        zox_tst_tp_audit(world, character, &faces);
        zox_tst_tp_underside.pairs += faces.pairs;
        zox_tst_tp_underside.missing += faces.missing;
        zox_tst_tp_underside.extra += faces.extra;
        zox_tst_tp_underside.extra_unneeded += faces.extra_unneeded;
        zox_tst_tp_underside.extra_stable += faces.extra_stable;
        const byte bad = faces.missing || faces.extra_unneeded;
        zox_tst_tp_underside_bad_frames += bad;
        if (bad || zox_tst_tp_underside_frames % 30 == 0) {
            zox_log("[tst] underside frame [%i] draws [%u] borders [%i] missing [%i] unneeded [%i] stable [%i]",
                zox_tst_tp_underside_frames, drawn - zox_tst_tp_underside_drawn,
                faces.pairs, faces.missing, faces.extra_unneeded, faces.extra_stable);
        }
        zox_tst_tp_underside_drawn = drawn;
        zox_tst_tp_underside_frames++;
        if (bad && !zox_tst_tp_underside_stale_captured) {
            zox_tst_tp_underside_stale_captured = 1;
            zox_tst_tp_photo("underside_stale.ppm");
        } else if (zox_tst_tp_underside_frames == 120) {
            zox_tst_tp_photo("underside.ppm");
            zox_tst_terrain_playtest_stage = 6;
        }
        return 0;
    }
    if (zox_tst_terrain_playtest_stage == 6) {
        zox_tst_tp_time = zox_current_time;
        zox_tst_terrain_playtest_stage = 7;
    }
    return 1;
}

void zox_tst_terrain_playtest_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_tp_underside_frames == 120, "underside checked [%i] drawn frames, expected 120", zox_tst_tp_underside_frames);
    zox_tst_check(zox_tst_tp_underside.pairs > 0, "no underside borders checked");
    zox_tst_check(!zox_tst_tp_underside.missing, "underside missing faces [%i]", zox_tst_tp_underside.missing);
    zox_tst_check(!zox_tst_tp_underside.extra_unneeded, "underside stale solid faces [%i] over [%i] frames (all hidden [%i])",
        zox_tst_tp_underside.extra_unneeded, zox_tst_tp_underside_bad_frames, zox_tst_tp_underside.extra);
    const char* files[4] = { "surface.ppm", "settled.ppm", "roaming.ppm", "underside.ppm" };
    for (byte i = 0; i < 4; i++) {
        FILE* file = fopen(zox_tst_path(files[i]), "rb");
        zox_tst_check(file, "no playtest capture [%s]", files[i]);
        if (file) fclose(file);
    }
}
