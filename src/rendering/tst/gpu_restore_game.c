// tst: gpu_restore_game, a gpu dispose and restore in a game (chunks, lod meshes, characters' skeletons, particles)
//  - live gpu objects (zox_tst_gr_live): none after a dispose, as many as before after a restore in the same frame
//  - while disposed (android's lost context, no gpu to make things on) nothing makes a gpu object
//  - restored, no new opengl errors over the next frames (ones from before are left to their own bug)
//  - run: bash bsh/tst.sh gpu_restore_game
//  - frames, not seconds: a system that makes gpu objects (dirty meshes, textures) does so within a frame or two
//  - drawn again: as many meshes draw (MeshRenderCount) after as before, within 600 frames (they mesh again over
//    frames, gpu meshes from their grids), and the picture's average colour back near the one before (gpu_restore's
//    compare: the sky where the terrain was changes it); the terrain stayed gone after a vulkan restore on android
//    (2026-11-21), its gpu meshes kept their old counts
//  - the hud hidden for the terrain comparison (nohud; its gpu objects are still counted): toasts and auto-hiding bars
//    changed the picture with game time stopped (updating_time, a restore starts it again), not because of the restore
#define zox_tst_grg_stage_frames 10
static inline int zox_tst_terrain_busy(ecs* world, entity terrain);
int zox_tst_grg_stage = 0, zox_tst_grg_frames = 0, zox_tst_grg_settled = 0;
int zox_tst_grg_before[zox_tst_gr_kinds], zox_tst_grg_disposed[zox_tst_gr_kinds], zox_tst_grg_restored[zox_tst_gr_kinds];
int zox_tst_grg_made[zox_tst_gr_kinds];     // the most made while disposed, over its frames
int zox_tst_grg_errors = 0, zox_tst_grg_errors_before = 0;    // opengl errors seen (zox_gpu_error_bits)
int zox_tst_grg_drawing_before = 0, zox_tst_grg_drawing_after = 0;
int zox_tst_grg_terrain_after = 0;
byte zox_tst_grg_shot = 0;      // a screenshot asked for (before, then after)
float zox_tst_grg_changed = 0;  // the average colour's change (0 to 765)
byte zox_tst_grg_android = 0;
uint zox_tst_grg_disposals_before = 0;
uint zox_tst_grg_restores_before = 0;

static inline void zox_tst_grg_link_census(ecs* world, const char* phase) {
    int commands = 0, grids = 0, tilemaps = 0, bones = 0, ubos = 0;
    zox_each_begin(MeshCommandGPULink);
        commands += zox_getv(e, MeshCommandGPULink).x != 0;
    zox_each_end();
    zox_each_begin(GridGPULink);
        grids += zox_getv(e, GridGPULink).x != 0;
    zox_each_end();
    zox_each_begin(TilemapUVsGPULink);
        tilemaps += zox_getv(e, TilemapUVsGPULink) != 0;
    zox_each_end();
    zox_each_begin(BoneIndexGPULink);
        bones += zox_getv(e, BoneIndexGPULink) != 0;
    zox_each_end();
    zox_each_begin(UboGPULink);
        ubos += zox_getv(e, UboGPULink) != 0;
    zox_each_end();
    zox_log("[tst] [metric] %s gpu links: commands [%i] grids [%i] tilemaps [%i] bones [%i] ubos [%i]",
        phase, commands, grids, tilemaps, bones, ubos);
}

// meshes with something to draw
int zox_tst_grg_drawing(ecs* world) {
    int count = 0;
    zox_each_begin(MeshRenderCount);
        zox_each_o(MeshRenderCount, render_count);
        if (render_count->value) count++;
    zox_each_end();
    return count;
}

int zox_tst_grg_terrain_drawing(ecs* world) {
    int count = 0;
    zox_each_begin(ChunkMesh);
        if (zox_getv(e, MeshRenderCount)) {
            count++;
        }
    zox_each_end();
    return count;
}

// things alive for a while (DestroyInTime running: particles, effects), which come and go between the two shots
int zox_tst_grg_particles(ecs* world) {
    int count = 0;
    zox_each_begin(DestroyInTime);
        zox_each_o(DestroyInTime, life);
        count += life->value > 0;
    zox_each_end();
    return count;
}

byte zox_tst_gpu_restore_game_ready(ecs* world) {
    zox_tst_grg_android = zox_tst_active && !strcmp(zox_tst_active->name, "gpu_restore_android");
    zox_tst_progress(zox_tst_grg_stage * 1000 + zox_tst_grg_frames);
    if (zox_tst_grg_stage == 0) {
        zox_tst_grg_frames++;
        nohud = !zox_tst_grg_android;
        if (zox_tst_grg_android) {
            set_app_setting_byte(world, main_app, "FPS", 1);
        }
        // Android covers the reported edge: Home while chunks are still loading. The native fixture uses settled play.
        const int busy = zox_valid(local_terrain) ? zox_tst_terrain_busy(world, local_terrain) : 0;
        if (zox_tst_grg_android) {
            zox_tst_waiting = "a live game with terrain still loading";
            const entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
            if (!zox_valid(canvas) || !busy) {
                return 0;
            }
        } else if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_grg_settled = busy ? 0 : zox_tst_grg_settled + 1;
        zox_tst_waiting = "the terrain and game to settle";
        zox_tst_grg_errors_before |= zox_gpu_error_bits();
        if (!zox_tst_grg_android && zox_tst_grg_settled < 3) {
            return 0;
        }
        // its effects gone first (a burst of particles in shot a, gone by b, was the picture changing)
        zox_tst_waiting = "the game to settle, no effects (DestroyInTime) alive";
        if (!zox_tst_grg_shot && !zox_tst_grg_android && zox_tst_grg_particles(world)) {
            return 0;
        }
        // Android's lifecycle keeps the same scene with time held still; its slow frames otherwise stretch temporary
        // effects' capped delta-time countdowns past the runner's checkpoint timeout.
        if (!zox_tst_grg_android && !zox_tst_grg_shot) {
            updating_time = 0;
            zox_tst_gr_screenshot("gpu_restore_game_a.ppm");
            zox_tst_grg_shot = 1;
        }
        if (!zox_tst_grg_android && zox_screenshot_request[0]) {
            zox_tst_waiting = "the screenshot before";
            return 0;
        }
        zox_tst_grg_shot = 0;
        // in one frame: nothing else makes or lets go of anything between
        zox_tst_gr_live(zox_tst_grg_before);
        zox_tst_grg_drawing_before = zox_tst_grg_drawing(world);
        zox_tst_grg_link_census(world, "before");
        if (zox_tst_grg_android) {
            zox_tst_grg_disposals_before = zox_gpu_disposals;
            zox_tst_grg_restores_before = zox_gpu_restores;
            zox_tst_grg_stage = 4;
            zox_tst_grg_frames = 0;
            zox_log("[tst] android_gpu_restore ready");
            return 0;
        }
        opengl_dispose_resources(world);
        zox_tst_gr_live(zox_tst_grg_disposed);
        opengl_restore_resources(world);
        updating_time = 0;
        zox_tst_grg_link_census(world, "restored");
        zox_tst_gr_live(zox_tst_grg_restored);
        zox_tst_grg_errors |= zox_gpu_error_bits();
        zox_tst_grg_stage = 3;
        zox_tst_grg_frames = 0;
        return 0;
    }
    zox_tst_grg_frames++;
    if (zox_tst_grg_stage == 4) {
        zox_tst_waiting = "adb to minimize and restore the game";
#ifdef zox_android
        char restored[PROP_VALUE_MAX];
        if (__system_property_get("debug.zoxel.tst_restored", restored) <= 0 || strcmp(restored, "1")) {
            return 0;
        }
#else
        return 0;
#endif
        zox_tst_grg_link_census(world, "android restored");
        zox_tst_gr_live(zox_tst_grg_restored);
        zox_tst_grg_errors |= zox_gpu_error_bits();
        updating_time = 0;
        zox_tst_grg_stage = 2;
        zox_tst_grg_frames = 0;
        return 0;
    }
    if (zox_tst_grg_stage == 1) {
        zox_tst_waiting = "frames disposed";
        int live[zox_tst_gr_kinds];
        zox_tst_gr_live(live);
        for (int i = 0; i < zox_tst_gr_kinds; i++) {
            if (live[i] > zox_tst_grg_made[i]) {
                zox_tst_grg_made[i] = live[i];
            }
        }
        if (zox_tst_grg_frames < zox_tst_grg_stage_frames) {
            return 0;
        }
        opengl_restore_resources(world);
        updating_time = 0;
        zox_tst_grg_stage = 2;
        zox_tst_grg_frames = 0;
        return 0;
    }
    zox_tst_waiting = "frames restored";
    zox_tst_grg_errors |= zox_gpu_error_bits();
    if (zox_tst_grg_stage == 3 && zox_tst_grg_frames >= zox_tst_grg_stage_frames) {
        // then disposed for a while
        opengl_dispose_resources(world);
        zox_tst_grg_stage = 1;
        zox_tst_grg_frames = 0;
        return 0;
    }
    if (zox_tst_grg_stage != 2 || zox_tst_grg_frames < zox_tst_grg_stage_frames) {
        return 0;
    }
    if (zox_tst_grg_android && (!zox_tst_player_spawn_ready(world) ||
        (zox_valid(local_terrain) && zox_tst_terrain_busy(world, local_terrain)))) {
        zox_tst_waiting = "the interrupted terrain load and player to finish after restoration";
        return 0;
    }
    zox_tst_waiting = "meshes drawn again";
    if (!zox_tst_grg_shot) {
        zox_tst_grg_drawing_after = zox_tst_grg_drawing(world);
        zox_tst_grg_terrain_after = zox_tst_grg_terrain_drawing(world);
        if (zox_tst_grg_drawing_after < zox_tst_grg_drawing_before && zox_tst_grg_frames < 600) {
            return 0;
        }
        zox_tst_gr_screenshot("gpu_restore_game_b.ppm");
        zox_tst_grg_shot = 1;
    }
    if (zox_screenshot_request[0]) {
        zox_tst_waiting = "the screenshot after";
        return 0;
    }
    zox_tst_grg_changed = zox_tst_grg_android ? 0 : zox_tst_gr_compare("gpu_restore_game_a.ppm", "gpu_restore_game_b.ppm");
    updating_time = 1;
    return 1;
}

void zox_tst_gpu_restore_game_check(ecs* world) {
    (void) world;
    for (int i = 0; i < zox_tst_gr_kinds; i++) {
        const char* kind = zox_tst_gr_kind_names[i];
        zox_log("[tst] [metric] live %s: [%i] before, [%i] disposed, [%i] restored, [%i] made while disposed", kind,
            zox_tst_grg_before[i], zox_tst_grg_disposed[i], zox_tst_grg_restored[i], zox_tst_grg_made[i]);
        zox_tst_check(zox_tst_grg_disposed[i] == 0, "disposed, [%i] %s still live", zox_tst_grg_disposed[i], kind);
        zox_tst_check(zox_tst_grg_android ? zox_tst_grg_restored[i] >= zox_tst_grg_before[i] :
            zox_tst_grg_restored[i] == zox_tst_grg_before[i], "restored, [%i] %s live, [%i] before",
            zox_tst_grg_restored[i], kind, zox_tst_grg_before[i]);
        zox_tst_check(zox_tst_grg_made[i] == 0, "[%i] %s made while disposed (no gpu on android then)", zox_tst_grg_made[i], kind);
    }
    zox_tst_check(zox_tst_grg_before[0] > 0, "nothing on the gpu to test");
    zox_tst_check(!zox_tst_grg_android ||
        (zox_gpu_disposals > zox_tst_grg_disposals_before && zox_gpu_restores > zox_tst_grg_restores_before),
        "android focus restoration did not dispose and restore the gpu");
    zox_log("[tst] [metric] meshes drawing: [%i] before, [%i] restored", zox_tst_grg_drawing_before, zox_tst_grg_drawing_after);
    zox_tst_check(zox_tst_grg_drawing_after >= zox_tst_grg_drawing_before * 9 / 10, "restored, [%i] meshes drawing, [%i] before",
        zox_tst_grg_drawing_after, zox_tst_grg_drawing_before);
    zox_tst_check(!zox_tst_grg_android || zox_tst_grg_terrain_after > 0,
        "no chunk meshes drew after Android restored an interrupted load");
    zox_log("[tst] [metric] the picture's average colour changed [%.1f] by the restore", zox_tst_grg_changed);
    zox_tst_check(zox_tst_grg_android || zox_tst_grg_changed <= 5,
        "restored, the settled picture's average colour changed [%.1f]", zox_tst_grg_changed);
    // ones it had before are another bug (doc/bugs.md), not the restore's
    zox_tst_check(!(zox_tst_grg_errors & ~zox_tst_grg_errors_before), "opengl errors after restoring, bits [%x] (%x before), bit n is code 0x500 + n",
        zox_tst_grg_errors, zox_tst_grg_errors_before);
}
