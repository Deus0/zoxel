// tst: perf_terrain, terrain alone: its loading, drawing and streaming, nothing else in the world to blur the numbers
//  - no player, npcs, hud or particles: a realm and terrain of its own (world_only.c), one streamer (level 1), one
//      camera looking over it from above the streamer
//  - load: from the streamer's spawn until every chunk is generated, lit, meshed and settled (zox_tst_terrain_busy)
//  - idle: 1 second standing still once loaded to stabilize its screenshot (idle rendering)
//  - stream: the streamer moves a chunk along x, 6 steps, each until it settles (stream remeshing)
//  - tst/perf_terrain.ppm: its view once loaded
//  - the stream's frames are profiled: its slowest frames and their systems, each system's slowest and average
//  - each step logs when each kind of work last ran (queued, generating, sides, meshes, lights, swaps): what held it up
//  - aggregate counters expose transition work and Vulkan texture staging, image creation and fence waits
//  - logs each phase's frames (frames.c: fps average and 1% low, frame times, frames under 60 and 30 fps), the load
//      and step times, and the chunk meshes (cpu and gpu) at the end; compare cpu and gpu meshing with --gpu_meshing
//  - numbers: zox_tst_seed=666 bash bsh/tst.sh perf_terrain --release --gpu --stress --far 8 [--vulkan] [--gpu_meshing]
#define zox_tst_perf_terrain_idle_ms 1000.0
#define zox_tst_perf_terrain_steps 2
#define zox_tst_perf_terrain_step_max 30.0
extern byte nohud;
extern char zox_screenshot_request[256];
byte zox_tst_perf_terrain_stage = 0;
entity zox_tst_perf_terrain_streamer = 0;
double zox_tst_perf_terrain_time = 0;      // when the phase or step began
int zox_tst_perf_terrain_settled = 0;      // frames in a row with nothing busy
int zox_tst_perf_terrain_step = 0;
double zox_tst_perf_terrain_steps_total = 0, zox_tst_perf_terrain_steps_fastest = 0, zox_tst_perf_terrain_steps_slowest = 0;
zox_tst_frames zox_tst_perf_terrain_frames;
// when each kind of work was last busy in a step (seconds into it): queued, generating, sides, meshes, lights, swaps
double zox_tst_perf_terrain_last[6];
static const char* zox_tst_perf_terrain_kinds[6] = { "queued", "generating", "sides", "meshes", "lights", "swaps" };

// settled: nothing busy for 3 frames in a row
static inline byte zox_tst_perf_terrain_settle(ecs* world, entity terrain) {
    // the walk over every chunk is the test's time, not the game's: left out of the frame times
    const double busy_start = get_time_ms();
    zox_tst_material_stats.exclude = 1;
    const int busy = zox_tst_terrain_busy(world, terrain);
    zox_tst_material_stats.exclude = 0;
    zox_tst_frames_exclude(&zox_tst_perf_terrain_frames, get_time_ms() - busy_start);
    const int kinds[6] = { zox_tst_perf_queued, zox_tst_perf_generating, zox_tst_perf_siding, zox_tst_perf_meshing,
        zox_tst_perf_lighting, zox_tst_perf_swapping };
    const double into = (get_time_ms() - zox_tst_perf_terrain_time) / 1000.0;
    for (byte k = 0; k < 6; k++) {
        if (kinds[k]) {
            zox_tst_perf_terrain_last[k] = into;
        }
    }
    zox_tst_progress(zox_tst_perf_terrain_stage * 1000000.0 + zox_tst_perf_terrain_step * 100000.0 + busy);
    zox_tst_perf_terrain_settled = busy ? 0 : zox_tst_perf_terrain_settled + 1;
    return zox_tst_perf_terrain_settled >= 3;
}

static inline void zox_tst_perf_terrain_camera(ecs* world, entity terrain) {
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    // high, looking down the land: near chunks below, far lods to the horizon
    const float3 eye = { 0, chunk * 3, -chunk * 2 };
    const float3 target = { 0, -chunk, chunk * 3 };
    spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 70, viewport_grid_cell(0, 1, 1));
    nohud = 1;
    const entity game_view = zox_get_link(world, main_cameras[0], RenderTextureLink);
    if (zox_valid(game_view)) {
        zox_setv(game_view, RenderDisabled, 1);
    }
}

byte zox_tst_perf_terrain_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const double now = get_time_ms();
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    if (zox_tst_perf_terrain_stage == 0) {
        if (!zox_settings_is_from_args("Far RD")) {
            terrain_lod_far = 1;
        }
        if (!zox_settings_is_from_args("Vertical RD")) {
            render_distance_y = 1;
        }
        zox_tst_perf_terrain_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { chunk * 0.5f, chunk, chunk * 0.5f });
        zox_setv(zox_tst_perf_terrain_streamer, StreamerLevel, 1);
        zox_tst_perf_terrain_camera(world, terrain);
        zox_tst_frames_begin(&zox_tst_perf_terrain_frames);
        zox_tst_perf_terrain_time = now;
        zox_tst_perf_terrain_stage = 1;
        return 0;
    }
    zox_tst_frames_tick(&zox_tst_perf_terrain_frames);
    if (zox_tst_perf_terrain_stage == 1) {
        zox_tst_waiting = "the terrain to load: generated, lit, meshed";
        // a frame or two before the streamer's first stream
        if (now - zox_tst_perf_terrain_time < 100 || !zox_tst_perf_terrain_settle(world, terrain)) {
            return 0;
        }
        zox_log("[tst] [metric] perf_terrain load: settled in [%.3fs]", (now - zox_tst_perf_terrain_time) / 1000.0);
        zox_tst_frames_log(&zox_tst_perf_terrain_frames, "perf_terrain load");
        zox_tst_frames_begin(&zox_tst_perf_terrain_frames);
        zox_tst_perf_terrain_time = now;
        zox_tst_perf_terrain_stage = 2;
        return 0;
    }
    if (zox_tst_perf_terrain_stage == 2) {
        zox_tst_waiting = "idle frames";
        zox_tst_progress(2000000.0 + zox_tst_perf_terrain_frames.count);
        if (now - zox_tst_perf_terrain_time < zox_tst_perf_terrain_idle_ms) {
            return 0;
        }
        zox_tst_frames_log(&zox_tst_perf_terrain_frames, "perf_terrain idle");
        // what it drew (tst/perf_terrain.ppm): reading it back holds a frame (~60ms), so before the stream counts;
        //  headless draws nothing (its cpu side alone: the streaming's systems and merges, no rendering)
#ifndef zox_headless
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("perf_terrain.ppm"));
#endif
        zox_tst_perf_terrain_stage = 3;
        return 0;
    }
    if (zox_tst_perf_terrain_stage == 3) {
        zox_tst_waiting = "its view's screenshot";
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_frames_begin(&zox_tst_perf_terrain_frames);
        zox_tst_perf_terrain_stage = 4;
        zox_tst_perf_terrain_step = -1;
        return 0;
    }
    // stream (stage 4): a step, then wait for it to settle; every frame profiled (what makes a streaming frame slow)
    zox_tst_profile_frame(world);
    zox_tst_waiting = "a stream step to settle";
    if (zox_tst_perf_terrain_step >= 0) {
        const double elapsed = (now - zox_tst_perf_terrain_time) / 1000.0;
        if (elapsed > zox_tst_perf_terrain_step_max) {
            zox_tst_check(0, "step [%i] didn't settle in [%.0fs]: generating [%i] sides [%i] meshes [%i] lights [%i] swapping [%i] queued [%i]",
                zox_tst_perf_terrain_step, zox_tst_perf_terrain_step_max, zox_tst_perf_generating, zox_tst_perf_siding,
                zox_tst_perf_meshing, zox_tst_perf_lighting, zox_tst_perf_swapping, zox_tst_perf_queued);
            return 1;
        }
        // its stream moved (a frame after the streamer did) and nothing's busy
        if (elapsed < 0.1 || zox_getv(zox_tst_perf_terrain_streamer, StreamDirty) || !zox_tst_perf_terrain_settle(world, terrain)) {
            return 0;
        }
        // what held the step up: when each kind of work last ran
        char held[256];
        int length = 0;
        for (byte k = 0; k < 6; k++) {
            length += snprintf(held + length, sizeof(held) - length, " %s [%.2fs]", zox_tst_perf_terrain_kinds[k],
                zox_tst_perf_terrain_last[k]);
        }
        zox_log("[tst] [metric] perf_terrain stream step [%i] settled in [%.3fs], last busy:%s", zox_tst_perf_terrain_step,
            elapsed, held);
        zox_tst_perf_terrain_steps_total += elapsed;
        zox_tst_perf_terrain_steps_slowest = elapsed > zox_tst_perf_terrain_steps_slowest ? elapsed : zox_tst_perf_terrain_steps_slowest;
        zox_tst_perf_terrain_steps_fastest = !zox_tst_perf_terrain_steps_fastest || elapsed < zox_tst_perf_terrain_steps_fastest ?
            elapsed : zox_tst_perf_terrain_steps_fastest;
    }
    zox_tst_perf_terrain_step++;
    if (zox_tst_perf_terrain_step >= zox_tst_perf_terrain_steps) {
        char label[128];
        zox_tst_frames_label(label, sizeof(label));
        zox_log("[tst] [metric] perf_terrain stream %s: steps [%i] settle in seconds average [%.3f] fastest [%.3f] slowest [%.3f]",
            label, zox_tst_perf_terrain_steps, zox_tst_perf_terrain_steps_total / zox_tst_perf_terrain_steps,
            zox_tst_perf_terrain_steps_fastest, zox_tst_perf_terrain_steps_slowest);
        zox_tst_frames_log(&zox_tst_perf_terrain_frames, "perf_terrain stream");
        zox_tst_profile_log(world, "perf_terrain stream");
        return 1;
    }
    float3 position = zox_getv(zox_tst_perf_terrain_streamer, Position3D);
    position.x += chunk;
    zox_setv(zox_tst_perf_terrain_streamer, Position3D, position);
    zox_tst_perf_terrain_time = now;
    zox_tst_perf_terrain_settled = 0;
    memset(zox_tst_perf_terrain_last, 0, sizeof(zox_tst_perf_terrain_last));
    return 0;
}

void zox_tst_perf_terrain_check(ecs* world) {
    zox_tst_perf_scale("perf_terrain");
    zox_log("[tst] [metric] perf_terrain transitions: roots [%u] plan matches [%u] prepares [%u] "
        "ready checks [%u] materials [%u] waits [%u] commits [%u]", zox_tst_transition_stats.roots,
        zox_tst_transition_stats.plan_matches, zox_tst_transition_stats.prepares,
        zox_tst_transition_stats.ready_checks, zox_tst_transition_stats.ready_materials,
        zox_tst_transition_stats.ready_waits, zox_tst_transition_stats.commits);
    zox_log("[tst] [metric] perf_terrain material traversal: materials [%u] meshes [%u] depth lookups [%u] children [%u]",
        zox_tst_material_stats.material_calls, zox_tst_material_stats.mesh_calls, zox_tst_material_stats.depth_calls,
        zox_tst_material_stats.children);
    zox_log("[tst] [metric] perf_terrain gpu grid stages (total / max ms): setup [%.2f / %.2f] fill [%.2f / %.2f] "
        "borders [%.2f / %.2f] pack [%.2f / %.2f]", zox_tst_gpu_grid_stats.setup_ms, zox_tst_gpu_grid_stats.setup_max,
        zox_tst_gpu_grid_stats.fill_ms, zox_tst_gpu_grid_stats.fill_max, zox_tst_gpu_grid_stats.borders_ms,
        zox_tst_gpu_grid_stats.borders_max, zox_tst_gpu_grid_stats.pack_ms, zox_tst_gpu_grid_stats.pack_max);
    zox_log("[tst] [metric] perf_terrain gpu grid setup (total / max ms): fetch [%.2f / %.2f] settle [%.2f / %.2f] "
        "block lights [%.2f / %.2f] depths [%.2f / %.2f]", zox_tst_gpu_grid_stats.fetch_ms,
        zox_tst_gpu_grid_stats.fetch_max, zox_tst_gpu_grid_stats.settle_ms, zox_tst_gpu_grid_stats.settle_max,
        zox_tst_gpu_grid_stats.blocks_ms, zox_tst_gpu_grid_stats.blocks_max, zox_tst_gpu_grid_stats.depths_ms,
        zox_tst_gpu_grid_stats.depths_max);
#ifdef zox_vulkan
    zox_log("[tst] [metric] perf_terrain textures: uploads [%u] images [%u] defers [%u] bytes [%llu] "
        "image [%.2fms] staging [%.2fms] commands [%.2fms] total [%.2fms] max [%.2fms]; "
        "fences [%u] total [%.2fms] max [%.2fms] garbage [%.2fms] resets [%.2fms] frame max [%.2fms at %u]",
        zox_tst_vulkan_texture_stats.uploads, zox_tst_vulkan_texture_stats.images,
        zox_tst_vulkan_texture_stats.defers, zox_tst_vulkan_texture_stats.bytes, zox_tst_vulkan_texture_stats.image_ms,
        zox_tst_vulkan_texture_stats.staging_ms, zox_tst_vulkan_texture_stats.commands_ms,
        zox_tst_vulkan_texture_stats.total_ms, zox_tst_vulkan_texture_stats.max_ms, zox_tst_vulkan_fence_stats.count,
        zox_tst_vulkan_fence_stats.total_ms, zox_tst_vulkan_fence_stats.max_ms, zox_tst_vulkan_fence_stats.garbage_ms,
        zox_tst_vulkan_fence_stats.resets_ms, zox_tst_vulkan_fence_stats.frame_max_ms,
        zox_tst_vulkan_fence_stats.frame_max);
#endif
    int meshes = 0, gpu_meshes = 0;
    zox_each_begin(MeshRenderCount);
        if (!zox_has(e, ChunkMesh) || zox_has(e, Disabled)) {
            continue;
        }
        meshes++;
        gpu_meshes += zox_has(e, GpuMesh);
    zox_each_end();
    zox_log("[tst] [metric] perf_terrain: [%i] chunk meshes shown, [%i] on the gpu, [%u] chunks drawn in all",
        meshes, gpu_meshes, zox_drawn_chunks);
    zox_tst_check(meshes, "no chunk meshes");
    zox_tst_frames_dispose(&zox_tst_perf_terrain_frames);
}

static void zox_tst_perf_terrain_setup(void) {
    memset(&zox_tst_transition_stats, 0, sizeof(zox_tst_transition_stats));
    memset(&zox_tst_material_stats, 0, sizeof(zox_tst_material_stats));
    memset(&zox_tst_gpu_grid_stats, 0, sizeof(zox_tst_gpu_grid_stats));
#ifdef zox_vulkan
    memset(&zox_tst_vulkan_texture_stats, 0, sizeof(zox_tst_vulkan_texture_stats));
    memset(&zox_tst_vulkan_fence_stats, 0, sizeof(zox_tst_vulkan_fence_stats));
#endif
    const char* atomic = getenv("zox_tst_atomic_transitions");
    if (atomic && (!strcmp(atomic, "0") || !strcmp(atomic, "1"))) {
        zox_chunks3_atomic_transitions = atomic[0] == '1';
    }
    zox_log("[tst] perf_terrain atomic transitions [%i]", zox_chunks3_atomic_transitions);
}

void zox_tsts_perf_terrain(ecs* world) {
    (void) world;
    zox_tst_add("perf_terrain", zox_tst_perf_terrain_ready, zox_tst_perf_terrain_check, 600);
    zox_tst_set_setup("perf_terrain", zox_tst_perf_terrain_setup, 1);
}
