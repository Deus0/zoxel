void render_camera_on_add(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        if (!zox_is_prefab(e) && (!zox_has(e, FrameBufferLink) || !zox_getv(e, FrameBufferLink) ||
            !zox_has(e, RenderBufferLink) || !zox_getv(e, RenderBufferLink))) {
            zox_add(e, RenderCameraDirty);
        }
    }
}

void render_camera_initialize_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PixelSize);
    zox_sys_out(FrameBufferLink);
    zox_sys_out(RenderBufferLink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, RenderCameraDirty);
        zox_sys_i(PixelSize, size);
        zox_sys_o(FrameBufferLink, fbo);
        zox_sys_o(RenderBufferLink, rbo);
        fbo->value = zox_gpu_create_fbo();
        if (!fbo->value) {
            zox_loge("Failed to create FBO on Render Camera [%s]", zox_getn(e));
            continue;
        }
        rbo->value = zox_gpu_create_rbo();
        if (!rbo) {
            zox_loge("Failed to create RBO on Render Camera [%s]", zox_getn(e));
            continue;
        }
        zox_gpu_set_rbo_size(rbo->value, size->value);
        zox_gpu_link_fbo_rbo(fbo->value, rbo->value);
        if (dbg_log) {
            zox_log("+ [%s] Render Camera Initialized [%ix%i]", zox_getn(e), size->value.x, size->value.y);
        }
    }
    zox_sys_on_end();
} zoxd_system(render_camera_initialize_system);
