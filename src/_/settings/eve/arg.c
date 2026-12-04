static void spawn_toggle_setting_arg(ecs* world, entity app) {
    const entity arg = spawn_arg(world, app, "toggle");
    zox_add(arg, ToggleSetting);
    set_ArgUsage(world, arg, "/toggle <setting>");
}

static void set_setting_arg_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        const entity arg = zox_get_link(world, request, ArgLink);
        if (!arg) {
            continue;
        }
        const byte toggle = zox_has(arg, ToggleSetting);
        if (!toggle && !zox_has(arg, SetSetting)) {
            continue;
        }
        const char* text = zox_get(request, ArgText)->value;
        entity setting_arg = arg;
        if (toggle) {
            if (!*text) {
                finish_arg(world, request, "Usage: /toggle <setting>");
                continue;
            }
            setting_arg = find_arg(world, zox_get_parent(world, arg), text);
            if (!setting_arg || !zox_has(setting_arg, SetSetting)) {
                finish_arg(world, request, "Unknown setting. Type /help");
                continue;
            }
        }
        const entity setting = zox_get_link(world, setting_arg, SettingLink);
        if (!setting || zox_has(setting, SettingUnsupported)) {
            finish_arg(world, request, "Setting unavailable");
            continue;
        }
        double value;
        if (toggle) {
            if (!zox_has(setting, SettingToggle) || !zox_has(setting, SettingByte)) {
                finish_arg(world, request, "This setting takes a value. Use /set");
                continue;
            }
            value = !zox_getv(setting, SettingByte);
        } else if (!parse_arg_number(text, &value)) {
            finish_arg(world, request, "Expected one finite number");
            continue;
        }
        if (zox_has(setting, SettingFloat)) {
            if (zox_has(setting, SettingFloatBounds)) {
                const float2 bounds = zox_getv(setting, SettingFloatBounds);
                if (value < bounds.x || value > bounds.y) {
                    finish_arg(world, request, "Value outside setting bounds");
                    continue;
                }
            }
            zox_setv(setting, SettingFloat, (float) value);
        } else if (zox_has(setting, SettingByte)) {
            const byte2 bounds = zox_has(setting, SettingByteBounds)
                ? zox_getv(setting, SettingByteBounds) : (byte2) { 0, 1 };
            if (value < bounds.x || value > bounds.y || trunc(value) != value) {
                finish_arg(world, request, "Expected an integer within setting bounds");
                continue;
            }
            zox_setv(setting, SettingByte, (byte) value);
        } else if (zox_has(setting, SettingInt)) {
            if (value < INT_MIN || value > INT_MAX || trunc(value) != value) {
                finish_arg(world, request, "Expected an integer within setting bounds");
                continue;
            }
            zox_setv(setting, SettingInt, (int) value);
        } else {
            finish_arg(world, request, "Unsupported setting type");
            continue;
        }
        zox_add(setting, Dirty);
        zox_add(setting, Refresh);
        finish_arg(world, request, toggle ? (value ? "Setting on" : "Setting off") : "Setting updated");
    }
}
