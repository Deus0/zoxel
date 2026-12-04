// tst: PostProcessing switches the live screen between its render texture and direct camera drawing, then back.
// The raw variant boots without post processing, so enabling it has to make everything the boot path would have made.
extern uint zox_tst_camera_render_passes;
extern uint zox_tst_ui_render_passes;
byte zox_tst_pp_stage = 0;
int zox_tst_pp_frames = 0;
byte zox_tst_pp_initial = 1;
entity zox_tst_pp_camera = 0;
entity zox_tst_pp_setting = 0;
int2 zox_tst_pp_window;
int zox_tst_pp_fbos = 0;
int zox_tst_pp_rbos = 0;
guint zox_tst_pp_fbo = 0;
guint zox_tst_pp_rbo = 0;
uint zox_tst_pp_pass = 0;
uint zox_tst_pp_ui_pass = 0;
const char* zox_tst_pp_files[3] = { "before.ppm", "after.ppm", "restored.ppm" };

static entity zox_tst_pp_find_setting(ecs* world) {
    iter it = zox_children(world, main_app);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], SettingPostProcessing)) {
                return it.entities[i];
            }
        }
    }
    return 0;
}

static byte zox_tst_pp_state(ecs* world, byte enabled) {
    const entity camera = main_cameras[0];
    if (!zox_valid(camera) || camera != zox_tst_pp_camera || zox_disable_post_processing == enabled) {
        return 0;
    }
    const int2 full = screen_to_canvas_size(zox_tst_pp_window, zox_getv(camera, ScreenToCanvas));
    const int2 expected = enabled ? scale_viewport(full) : full;
    if (!int2_equals(zox_getv(camera, PixelSize), expected)) {
        return 0;
    }
    const entity texture = zox_get_link(world, camera, RenderTextureLink);
    if (!enabled) {
        return !zox_has(camera, RenderCamera) && !zox_valid(texture);
    }
    return zox_has(camera, RenderCamera) && !zox_has(camera, RenderCameraDirty) &&
        zox_getv(camera, FrameBufferLink) && zox_getv(camera, RenderBufferLink) && zox_valid(texture) &&
        zox_getv(texture, TextureGPULink) && !zox_has(texture, RenderTextureDirty) &&
        !zox_has(texture, Initialize) && !zox_has(texture, PreInitialize) &&
        int2_equals(zox_getv(texture, TextureSize), expected);
}

static byte zox_tst_pp_change(ecs* world, byte value) {
    return set_app_setting_byte(world, main_app, "PostProcessing", value);
}

byte zox_tst_post_processing_ready(ecs* world) {
    if (!zox_valid(main_app) || !zox_valid(main_cameras[0])) {
        zox_tst_waiting = "the menu camera";
        return 0;
    }
    zox_tst_pp_frames++;
    zox_tst_progress(zox_tst_pp_stage * 1000 + zox_tst_pp_frames);
    if (zox_screenshot_request[0]) {
        return 0;
    }
    if (!(zox_tst_pp_stage % 2) &&
        (zox_tst_camera_render_passes <= zox_tst_pp_pass || zox_tst_ui_render_passes <= zox_tst_pp_ui_pass)) {
        zox_tst_waiting = "a render pass in this path";
        return 0;
    }
    if (zox_tst_pp_stage == 0) {
        zox_tst_waiting = "the initial render path";
        zox_tst_pp_camera = main_cameras[0];
        zox_tst_pp_window = zox_getv(main_app, WindowSize);
        zox_tst_pp_setting = zox_tst_pp_find_setting(world);
        if (zox_tst_pp_frames < 10 || !zox_tst_pp_state(world, zox_tst_pp_initial)) {
            return 0;
        }
        zox_tst_check(zox_valid(zox_tst_pp_setting), "no PostProcessing setting");
        zox_tst_pp_fbos = zox_gpu_fbos_live;
        zox_tst_pp_rbos = zox_gpu_rbos_live;
        zox_tst_pp_fbo = zox_has(zox_tst_pp_camera, FrameBufferLink) ? zox_getv(zox_tst_pp_camera, FrameBufferLink) : 0;
        zox_tst_pp_rbo = zox_has(zox_tst_pp_camera, RenderBufferLink) ? zox_getv(zox_tst_pp_camera, RenderBufferLink) : 0;
        zox_tst_check(zox_has(zox_tst_pp_setting, SettingTabVideo), "PostProcessing isn't on the video tab");
        zox_tst_check(zox_has(zox_tst_pp_setting, SettingToggle), "PostProcessing isn't a toggle");
    } else if (zox_tst_pp_stage == 2) {
        zox_tst_waiting = "the live render path to switch";
        if (!zox_tst_pp_state(world, !zox_tst_pp_initial)) {
            return 0;
        }
    } else if (zox_tst_pp_stage == 4) {
        zox_tst_waiting = "the initial render path to restore";
        if (!zox_tst_pp_state(world, zox_tst_pp_initial)) {
            return 0;
        }
    } else if (zox_tst_pp_stage == 5) {
        return 1;
    }
    if (zox_tst_pp_stage % 2 == 0) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s",
            zox_tst_path(zox_tst_pp_files[zox_tst_pp_stage / 2]));
    } else {
        const byte value = zox_tst_pp_stage == 1 ? !zox_tst_pp_initial : zox_tst_pp_initial;
        zox_tst_pp_pass = zox_tst_camera_render_passes;
        zox_tst_pp_ui_pass = zox_tst_ui_render_passes;
        zox_tst_check(zox_tst_pp_change(world, value), "the PostProcessing setting couldn't be changed");
    }
    zox_tst_pp_stage++;
    zox_tst_pp_frames = 0;
    return 0;
}

void zox_tst_post_processing_check(ecs* world) {
    (void) world;
    const int extra = !zox_tst_pp_initial && !zox_tst_pp_fbo ? 1 : 0;
    zox_tst_check(zox_gpu_fbos_live == zox_tst_pp_fbos + extra, "fbos leaked [%i] -> [%i], expected [%i]",
        zox_tst_pp_fbos, zox_gpu_fbos_live, zox_tst_pp_fbos + extra);
    zox_tst_check(zox_gpu_rbos_live == zox_tst_pp_rbos + extra, "rbos leaked [%i] -> [%i], expected [%i]",
        zox_tst_pp_rbos, zox_gpu_rbos_live, zox_tst_pp_rbos + extra);
    if (zox_tst_pp_initial) {
        zox_tst_check(zox_getv(zox_tst_pp_camera, FrameBufferLink) == zox_tst_pp_fbo, "the camera's fbo wasn't reused");
        zox_tst_check(zox_getv(zox_tst_pp_camera, RenderBufferLink) == zox_tst_pp_rbo, "the camera's rbo wasn't reused");
    }
    byte* images[3] = { 0 };
    int2 sizes[3];
    for (byte i = 0; i < 3; i++) {
        images[i] = zox_tst_load_ppm(zox_tst_path(zox_tst_pp_files[i]), &sizes[i]);
        zox_tst_check(images[i], "[%s] wasn't saved", zox_tst_pp_files[i]);
        if (!images[i]) {
            continue;
        }
        zox_tst_check(int2_equals(sizes[i], zox_tst_pp_window), "[%s] has the wrong size", zox_tst_pp_files[i]);
        const byte* clear = zox_tst_ppm_pixel(images[i], sizes[i], 0, 0);
        int drawn = 0;
        for (int y = 0; y < sizes[i].y; y++) {
            for (int x = 0; x < sizes[i].x; x++) {
                drawn += zox_tst_pixel_difference(zox_tst_ppm_pixel(images[i], sizes[i], x, y), clear) > 12;
            }
        }
        zox_log("[tst] PostProcessing [%s]: [%i] drawn pixels", zox_tst_pp_files[i], drawn);
        zox_tst_check(drawn > sizes[i].x * sizes[i].y / 20, "[%s] is blank [%i]", zox_tst_pp_files[i], drawn);
    }
    if (images[0] && images[1] && int2_equals(sizes[0], sizes[1])) {
        int changed = 0;
        for (int y = 0; y < sizes[0].y; y++) {
            for (int x = 0; x < sizes[0].x; x++) {
                changed += zox_tst_pixel_difference(zox_tst_ppm_pixel(images[0], sizes[0], x, y),
                    zox_tst_ppm_pixel(images[1], sizes[1], x, y)) > 12;
            }
        }
        zox_tst_check(changed > sizes[0].x * sizes[0].y / 100, "the on and off views are the same [%i]", changed);
    }
    for (byte i = 0; i < 3; i++) {
        free(images[i]);
    }
}

void zox_tst_post_processing_setup() {
    zox_tst_pp_initial = 1;
    zox_disable_post_processing = 0;
}

void zox_tst_post_processing_raw_setup() {
    zox_tst_pp_initial = 0;
    zox_disable_post_processing = 1;
}

void zox_tsts_post_processing(ecs* world) {
    zox_tst_add("post_processing_toggle", zox_tst_post_processing_ready, zox_tst_post_processing_check, 40);
    zox_tst_set_setup("post_processing_toggle", zox_tst_post_processing_setup, 1);
    zox_tst_add("post_processing_toggle_raw", zox_tst_post_processing_ready, zox_tst_post_processing_check, 40);
    zox_tst_set_setup("post_processing_toggle_raw", zox_tst_post_processing_raw_setup, 1);
}
