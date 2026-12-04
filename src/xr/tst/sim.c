// tst: xr_sim_eyes, the XR simulator draws two eyes side by side (sim/_.c, fun/eye_render.c)
//  - on the menus with --xr-sim's setup, the test level (flat): the xr camera spawns, no screen camera
//  - screenshots the window (tst/xr_sim.ppm): each half drew the world, not just its clear colour,
//      and the halves differ a little (64mm apart), not a lot (the same view)
//  - stood above the ground looking level: the ground (coloured, its texture and reach vary) under the horizon,
//      the sky (grey) above, upright (the projection once flipped y: the ground drew on top, its faces inside out)
//  - run: bash bsh/tst.sh xr_sim_eyes
extern char zox_screenshot_request[256];
byte zox_tst_xr_sim_started = 0;
byte zox_tst_xr_sim_shot = 0;
int zox_tst_xr_sim_shots = 0;
int zox_tst_xr_sim_last[2] = { -1, -1 };  // the last screenshot's coloured pixels, top and bottom of the left eye
#define zox_tst_xr_sim_shots_max 16

// the left eye's coloured pixels (the ground's, the sky's grey has none) over and under its horizon, -1 without it
// returns an eye's pixel count, 0 without a screenshot
static inline int zox_tst_xr_sim_coloured(const char* path, int coloured[2]) {
    coloured[0] = coloured[1] = -1;
    int2 size;
    byte* pixels = zox_tst_load_ppm(path, &size);
    if (!pixels) {
        return 0;
    }
    coloured[0] = coloured[1] = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x / 2; x++) {
            const byte* p = zox_tst_ppm_pixel(pixels, size, x, y);
            const int saturation = int_max(p[0], int_max(p[1], p[2])) - int_min(p[0], int_min(p[1], p[2]));
            coloured[y >= size.y / 2] += saturation > 40;
        }
    }
    free(pixels);
    return size.x / 2 * size.y;
}

void zox_tst_xr_sim_setup() {
    zox_tst_level_setup();
    zox_xr_sim = 1;
    zox_xr_active = 1;
    zox_huds3D = 1;
}

byte zox_tst_xr_sim_eyes_ready(ecs* world) {
    if (!zox_valid(xr_camera)) {
        zox_tst_waiting = "the xr camera";
        return 0;
    }
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    zox_tst_waiting = "the world to draw";
    if (!zox_tst_xr_sim_started) {
        zox_tst_xr_sim_started = 1;
        remove(zox_tst_path("xr_sim.ppm"));
        // stood above the flat ground, looking level
        // placed as a game's start places it, the roam takes it up (fun/roam.c)
        zox_setv(xr_camera, Position3D, ((float3) { 0, 6, 0 }));
        zox_setv(xr_camera, Rotation3D, float4_identity);
        zox_setv(xr_camera, LocalRotation3D, float4_identity);
        // An external camera turn must reset the old roam too, even when its position hasn't changed.
        xr_roam_started = 1;
        xr_roam.euler = (float3) { -0.7f, 0, 0 };
        xr_roam_written = zox_getv(xr_camera, Position3D);
        xr_roam_written_rotation = quaternion_from_euler(xr_roam.euler);
        xr_sim_head_euler = float3_zero;
        zox_tst_lids_make_void(world, xr_camera);   // the orientation check assumes grey sky, not coloured skybox pixels
        prefab_add_streamer(world, xr_camera);
        zox_set_link(world, xr_camera, StreamLink, terrain);
        zox_setv(xr_camera, StreamerLevel, 1);
    }
    if (zox_get(terrain, TerrainSpawnQueue)->count || zox_tst_chunks_busy(world, terrain)) {
        zox_tst_waiting = "the test terrain to stream and settle";
        return 0;
    }
    // Consecutive completed screenshots, not a frame count: nearly empty streaming frames can match too, so require
    //  the final check's ground coverage as well. A wrong picture that's settled still fails on the last shot.
    if (zox_screenshot_request[0]) {
        return 0;
    }
    if (zox_tst_xr_sim_shot) {
        zox_tst_xr_sim_shot = 0;
        zox_tst_xr_sim_shots++;
        int coloured[2];
        const int total = zox_tst_xr_sim_coloured(zox_tst_path("xr_sim.ppm"), coloured);
        zox_tst_progress(zox_tst_xr_sim_shots);
        const byte same = coloured[0] >= 0 && zox_tst_xr_sim_last[0] >= 0 && abs(coloured[0] - zox_tst_xr_sim_last[0]) <= 50 &&
            abs(coloured[1] - zox_tst_xr_sim_last[1]) <= coloured[1] / 100 + 50;
        zox_tst_xr_sim_last[0] = coloured[0];
        zox_tst_xr_sim_last[1] = coloured[1];
        zox_log("[tst] xr_sim_eyes shot [%i]: coloured top [%i] bottom [%i]", zox_tst_xr_sim_shots, coloured[0], coloured[1]);
        if ((same && coloured[1] > total * 0.01f) || zox_tst_xr_sim_shots >= zox_tst_xr_sim_shots_max) {
            return 1;
        }
    }
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("xr_sim.ppm"));
    zox_tst_xr_sim_shot = 1;
    return 0;
}

void zox_tst_xr_sim_eyes_check(ecs* world) {
    (void) world;
    zox_tst_check(!zox_valid(main_cameras[0]) || zox_has(main_cameras[0], XrCamera), "the main camera isn't the xr camera");
    int2 size;
    byte* pixels = zox_tst_load_ppm(zox_tst_path("xr_sim.ppm"), &size);
    zox_tst_check(pixels != NULL, "no screenshot tst/xr_sim.ppm");
    if (!pixels) {
        return;
    }
    const int half = size.x / 2;
    // how many of each half's pixels aren't the clear colour, and how far the halves differ
    int drawn[2] = { 0, 0 };
    double difference = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < half; x++) {
            for (int i = 0; i < 2; i++) {
                const byte* p = zox_tst_ppm_pixel(pixels, size, x + i * half, y);
                drawn[i] += abs(p[0] - xr_clear_color.r) + abs(p[1] - xr_clear_color.g) + abs(p[2] - xr_clear_color.b) > 12;
            }
            const byte* a = zox_tst_ppm_pixel(pixels, size, x, y);
            const byte* b = zox_tst_ppm_pixel(pixels, size, x + half, y);
            difference += abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]);
        }
    }
    const float total = (float) half * size.y;
    difference /= total * 3;
    zox_log("[tst] [metric] xr_sim_eyes drawn [%.2f] [%.2f], halves differ by [%.1f] a channel", drawn[0] / total, drawn[1] / total, difference);
    zox_tst_check(drawn[0] > total * 0.3f && drawn[1] > total * 0.3f, "an eye drew little but its clear colour [%.2f] [%.2f]", drawn[0] / total, drawn[1] / total);
    // coloured pixels (the ground's, the sky's grey has none) in each half of the left eye, all below the horizon
    int coloured[2] = { 0, 0 };
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < half; x++) {
            const byte* p = zox_tst_ppm_pixel(pixels, size, x, y);
            const int saturation = int_max(p[0], int_max(p[1], p[2])) - int_min(p[0], int_min(p[1], p[2]));
            coloured[y >= size.y / 2] += saturation > 40;
        }
    }
    zox_log("[tst] xr_sim_eyes coloured pixels, top half [%i] bottom half [%i]", coloured[0], coloured[1]);
    zox_tst_check(coloured[1] > total * 0.01f && coloured[0] * 10 < coloured[1], "not upright: the ground (coloured) isn't under the horizon, top half [%i] bottom half [%i]", coloured[0], coloured[1]);
    zox_tst_check(difference > 0.01f, "the eyes drew the same image, no parallax");
    zox_tst_check(difference < 40, "the eyes drew different things [%.1f]", difference);
    free(pixels);
}

void zox_tsts_xr_sim(ecs* world) {
    zox_tst_add("xr_sim_eyes", zox_tst_xr_sim_eyes_ready, zox_tst_xr_sim_eyes_check, 60);
    zox_tst_set_setup("xr_sim_eyes", zox_tst_xr_sim_setup, 1);
}
