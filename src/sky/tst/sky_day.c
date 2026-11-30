// tst: sky_day, the sky shader through a day (res/shaders/skybox.frag, doc/plans/day_night.md)
//  - a paused realm, its sun, a camera and its skybox; no game, player, terrain or weather
//  - dawn, noon, dusk and midnight: the camera looking at the sun (up at midnight), a screenshot each
//  - the middle is bright in the day and the sun's sunset colour at dawn and dusk; midnight's sky is dark
//  - run: bash bsh/tst.sh sky_day
extern char zox_screenshot_request[256];
#define zox_tst_sky_day_times 4
const float zox_tst_sky_day_of[zox_tst_sky_day_times] = { 0.27f, 0.5f, 0.73f, 0 };
const char* zox_tst_sky_day_names[zox_tst_sky_day_times] = { "dawn", "noon", "dusk", "midnight" };
const color_rgb zox_tst_sky_day_sunset_rgb = { 255, 60, 200 };
const float3 zox_tst_sky_day_sunset = { 1.0f, 60.0f / 255.0f, 200.0f / 255.0f };
float3 zox_tst_sky_day_middle[zox_tst_sky_day_times];
float zox_tst_sky_day_mean[zox_tst_sky_day_times];
entity zox_tst_sky_day_realm = 0;
entity zox_tst_sky_day_camera = 0;
entity zox_tst_sky_day_skybox = 0;
int zox_tst_sky_day_index = -1;
int zox_tst_sky_day_settled = 0;
byte zox_tst_sky_day_shot = 0;

byte zox_tst_sky_day_read(const char* path, float3* middle, float* mean) {
    int2 size;
    byte* pixels = zox_tst_load_ppm(path, &size);
    if (!pixels) {
        return 0;
    }
    double sum[3] = { 0, 0, 0 }, all = 0;
    int count = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const byte* rgb = zox_tst_ppm_pixel(pixels, size, x, y);
            all += (rgb[0] + rgb[1] + rgb[2]) / 3.0;
            if (abs(x - size.x / 2) < size.x / 40 && abs(y - size.y / 2) < size.y / 40) {
                sum[0] += rgb[0];
                sum[1] += rgb[1];
                sum[2] += rgb[2];
                count++;
            }
        }
    }
    free(pixels);
    *middle = count ? (float3) { sum[0] / count, sum[1] / count, sum[2] / count } : float3_zero;
    *mean = all / (size.x * size.y);
    return count > 0;
}

byte zox_tst_sky_day_spawn(ecs* world) {
    if (!zox_valid(main_app) || !zox_valid(shader_skybox) || !zox_getv(shader_skybox, ShaderGPULink).x) {
        zox_tst_waiting = "the skybox shader";
        return 0;
    }
    zox_tst_sky_day_realm = zox_ins(world, prefab_realm);
    zox_setv(zox_tst_sky_day_realm, ClockScale, 0);
    spawn_sun(world, zox_tst_sky_day_realm, zox_tst_sky_day_sunset_rgb);
    zox_tst_sky_day_camera = spawn_viewport_camera(world, main_app, float3_zero, quaternion_identity, 90,
        viewport_grid_cell(0, 1, 1));
    zox_link(world, zox_tst_sky_day_camera, RealmLink, zox_tst_sky_day_realm);
    zox_tst_sky_day_skybox = spawn_skybox(world, zox_tst_sky_day_camera, shader_skybox);
    set_skybox_colors(world, zox_tst_sky_day_skybox, (color_rgb) { 70, 100, 160 }, (color_rgb) { 180, 140, 110 });
    zox_tst_sky_day_index = 0;
    return 1;
}

byte zox_tst_sky_day_ready(ecs* world) {
    if (zox_tst_sky_day_index < 0 && !zox_tst_sky_day_spawn(world)) {
        return 0;
    }
    if (zox_tst_sky_day_index >= zox_tst_sky_day_times) {
        return 1;
    }
    const int i = zox_tst_sky_day_index;
    zox_tst_progress(i * 10 + zox_tst_sky_day_settled);
    if (zox_tst_sky_day_shot) {
        zox_tst_waiting = "the sky screenshot";
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_sky_day_shot = 0;
        zox_tst_sky_day_settled = 0;
        zox_tst_sky_day_index++;
        return zox_tst_sky_day_index >= zox_tst_sky_day_times;
    }
    zox_tst_waiting = "the camera and sky at each time of day";
    const float time_of_day = zox_tst_sky_day_of[i];
    const float3 sun = sun_direction_at(time_of_day);
    const float3 look = sun.y > 0 ? sun : float3_up;
    zox_setv(zox_tst_sky_day_realm, ClockTime, (time_of_day - sun_day_start + 1) * sun_day_length);
    const float4 rotation = camera_look_at(float3_zero, look);
    zox_setv(zox_tst_sky_day_camera, Rotation3D, rotation);
    zox_setv(zox_tst_sky_day_camera, LocalRotation3D, rotation);
    const float3 camera_sun = zox_getv(zox_tst_sky_day_camera, SunDirection);
    const float4 seen = camera_project_point(zox_getv(zox_tst_sky_day_camera, ViewProjectionMatrix), look);
    if (float3_distance(camera_sun, sun) > 0.0001f || seen.w <= 0 || fabsf(seen.x) + fabsf(seen.y) > 0.0001f ||
        !zox_getv(zox_tst_sky_day_skybox, MeshGPULink).x)
    {
        zox_tst_sky_day_settled = 0;
        return 0;
    }
    if (++zox_tst_sky_day_settled < 2) {
        return 0;
    }
    char name[64];
    snprintf(name, sizeof(name), "sky_%s.ppm", zox_tst_sky_day_names[i]);
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
    zox_tst_sky_day_shot = 1;
    return 0;
}

void zox_tst_sky_day_check(ecs* world) {
    (void) world;
    for (int i = 0; i < zox_tst_sky_day_times; i++) {
        char name[64];
        snprintf(name, sizeof(name), "sky_%s.ppm", zox_tst_sky_day_names[i]);
        const byte read = zox_tst_sky_day_read(zox_tst_path(name), &zox_tst_sky_day_middle[i], &zox_tst_sky_day_mean[i]);
        zox_tst_check(read, "no screenshot at [%s]", zox_tst_sky_day_names[i]);
        const float3 m = zox_tst_sky_day_middle[i];
        zox_log("[tst] sky_day: [%s] the middle [%.0f %.0f %.0f], the sky [%.0f]", zox_tst_sky_day_names[i], m.x, m.y, m.z, zox_tst_sky_day_mean[i]);
    }
    const float3* m = zox_tst_sky_day_middle;
    for (int i = 0; i < 3; i++) {
        const float brightest = float_max(m[i].x, float_max(m[i].y, m[i].z));
        zox_tst_check(brightest > 200, "the sun isn't in the middle at [%s] [%.0f %.0f %.0f]",
            zox_tst_sky_day_names[i], m[i].x, m[i].y, m[i].z);
    }
    const float3 c = zox_tst_sky_day_sunset;
    const int strong = c.x >= c.y && c.x >= c.z ? 0 : c.y >= c.z ? 1 : 2;
    const int weak = c.x <= c.y && c.x <= c.z ? 0 : c.y <= c.z ? 1 : 2;
    for (int i = 0; i < 3; i += 2) {
        const float v[3] = { m[i].x, m[i].y, m[i].z };
        zox_tst_check(v[strong] >= v[0] && v[strong] >= v[1] && v[strong] >= v[2] && v[weak] <= v[0] && v[weak] <= v[1] && v[weak] <= v[2],
            "[%s]'s sun [%.0f %.0f %.0f] isn't the sunset's colour", zox_tst_sky_day_names[i], v[0], v[1], v[2]);
    }
    zox_tst_check(zox_tst_sky_day_mean[3] < zox_tst_sky_day_mean[1] * 0.4f, "midnight's sky [%.0f] isn't dark beside noon's [%.0f]",
        zox_tst_sky_day_mean[3], zox_tst_sky_day_mean[1]);
}

void zox_tsts_sky_day(ecs* world) {
    zox_tst_add("sky_day", zox_tst_sky_day_ready, zox_tst_sky_day_check, 30);
    zox_tst_set_setup("sky_day", zox_tst_world_setup, 1);
}
