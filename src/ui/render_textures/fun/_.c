void on_set_viewport_scale(ecs* world, entity app) {
    // TODO: Apply to actual viewport??
#ifdef zox_safety_checks
    if (!zox_valid(app)) {
        zox_loge("App invalid in RenderSettings");
        return;
    }
#endif
    zox_add(app, WindowSizeDirty);
    entity canvas = zox_get_link(world, app, CanvasLink);
    if (!zox_valid(canvas)) {
        zox_logw("App has no Canvas in RenderSettings");
        return;
    }
    entity render_texture = zox_get_child_by_id(world, canvas, zox_id(RenderTexture));
    if (zox_valid(render_texture)) {
        zox_add(render_texture, LayoutSizeDirty);
    }
}

static void delete_camera_render_texture(ecs* world, entity camera) {
    const entity texture = zox_valid(camera) ? zox_get_link(world, camera, RenderTextureLink) : 0;
    if (zox_valid(texture)) {
        zox_delete(texture);
    }
}

void on_set_post_processing(ecs* world, entity app) {
    if (!zox_valid(app)) {
        return;
    }
    zox_add(app, WindowSizeDirty);
    for (byte i = 0; i < max_cameras; i++) {
        const entity camera = main_cameras[i];
        if (!zox_valid(camera) || zox_has(camera, XrCamera)) {
            continue;
        }
        if (zox_disable_post_processing) {
            delete_camera_render_texture(world, camera);
        } else if (!zox_valid(zox_get_link(world, camera, RenderTextureLink))) {
            const entity player = zox_players[i];
            const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
            if (zox_valid(canvas)) {
                const int2 size = screen_to_canvas_size(zox_getv(app, WindowSize), zox_getv(camera, ScreenToCanvas));
                spawn_game_render_texture(world, canvas, camera, size, i == 0);
            }
        }
    }
    zox_each_begin(CameraViewport);
        if (zox_disable_post_processing) {
            delete_camera_render_texture(world, e);
        }
        zox_add(e, Dirty);
    zox_each_end();
}
