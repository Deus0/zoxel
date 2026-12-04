/*void zox_settings_apps(ecs* world, entity app) {
    zox_add(spawn_setting_byte(world, app, "Fullscreen", fullscreen), SettingTabVideo);
    zox_add(spawn_setting_byte(world, app, "VSync", vsync), SettingTabVideo);
}*/

void zox_settings_apps(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_toggle_setting_arg(world, e);
        setting_tags(world, spawn_setting_byte(world, e, "Fullscreen", fullscreen), zox_id(SettingTabVideo), zox_id(SettingFullscreen));
        setting_tags(world, spawn_setting_byte(world, e, "VSync", vsync), zox_id(SettingTabVideo), zox_id(SettingVsync));
    }
}

void zox_settings_dirty_apps(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (zox_has(e, SettingByte)) {
            byte value = zox_getv(e, SettingByte);
            if (dbg_log) {
                zox_log("Byte Setting [apps] [%s] Set [%i]",
                    name->value,
                    value);
            }
            if (zox_has(e, SettingFullscreen)) {
                fullscreen = value;
                if (fullscreen_override) {
                    fullscreen = 1;
                    fullscreen_override = 0;
                }
                entity app = zox_get_parent(world, e);
                if (zox_valid(app)) {
                    zox_set_app_fullscreen(
                        world,
                        app,
                        fullscreen);
                } else {
                    zox_loge("App parent not found");
                }
            } else if (zox_has(e, SettingVsync)) {
                vsync = value;
                on_set_vsync(vsync);
            }
        }
    }
}

