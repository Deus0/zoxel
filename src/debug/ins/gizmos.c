#ifdef zox_debug
zox_tag(GizmosWindow);
zox_tag(GizmoSettingRow);
zox_tag(SettingTerrainGizmos);
zox_tag(SettingCharacterGizmos);
zox_tag(SettingVodeGizmos);
zox_tag(SettingLightGizmos);
zox_tag(SettingGravityGizmos);
zox_tag(SettingIntersectGizmos);

static void gizmos_settings_spawn(iter* it) {
    zox_sys_world();
    const byte2 cube_modes = { 0, zox_cubeline_debug_end - 1 };
    for (int i = 0; i < it->count; i++) {
        const entity app = it->entities[i];
        const entity terrain = spawn_setting_byte_slider(world, app, "Terrain Gizmos", 0, cube_modes);
        setting_tags(world, terrain, zox_id(SettingTabDebug), zox_id(SettingTerrainGizmos));
        zox_add(terrain, SettingGizmo);
        const entity characters = spawn_setting_byte_slider(world, app, "Character Gizmos", 0, cube_modes);
        setting_tags(world, characters, zox_id(SettingTabDebug), zox_id(SettingCharacterGizmos));
        zox_add(characters, SettingGizmo);
        const entity vodes = spawn_setting_byte_slider(world, app, "Vode Gizmos", 0, cube_modes);
        setting_tags(world, vodes, zox_id(SettingTabDebug), zox_id(SettingVodeGizmos));
        zox_add(vodes, SettingGizmo);
        const entity lights = spawn_setting_byte_slider(world, app, "Lights Gizmos", zox_debug_lights,
            (byte2) { 0, terrain_depth_limits.y + 1 });
        setting_tags(world, lights, zox_id(SettingTabDebug), zox_id(SettingLightGizmos));
        zox_add(lights, SettingGizmo);
        const entity gravity = spawn_setting_byte(world, app, "Gravity Gizmos", zox_debug_gravity);
        setting_tags(world, gravity, zox_id(SettingTabDebug), zox_id(SettingGravityGizmos));
        zox_add(gravity, SettingGizmo);
        const entity intersect = spawn_setting_byte(world, app, "Intersects", zox_dbg_intersect);
        setting_tags(world, intersect, zox_id(SettingTabDebug), zox_id(SettingIntersectGizmos));
        zox_add(intersect, SettingGizmo);
    }
}

static void sync_gizmo_setting_row(ecs* world, entity setting, byte value) {
    const entity row = zox_get_link(world, setting, GizmoSettingRow);
    if (!row) {
        return;
    }
    if (zox_has(setting, SettingToggle)) {
        if (zox_getv(row, ActiveState) != value) {
            zox_setv(row, ActiveState, value);
            zox_add(row, ActiveStateDirty);
        }
        return;
    }
    const entity handle = zox_get_child_by_id(world, row, zox_id(SlideBounds));
    if (handle && !zox_getv(handle, DraggableState)) {
        const int4 constraints = zox_getv(handle, LayoutConstraints);
        const byte2 bounds = zox_getv(setting, SettingByteBounds);
        const float ratio = (float) (value - bounds.x) / (bounds.y - bounds.x);
        int2 position = zox_getv(handle, LayoutPosition);
        position.x = constraints.x + (int) roundf(ratio * (constraints.y - constraints.x));
        zox_setv(handle, LayoutPosition, position);
    }
    const entity text = zox_get_child_by_id(world, row, zox_id(Text));
    if (text) {
        char label[128];
        snprintf(label, sizeof(label), "%s [%u]", zox_get(setting, ZoxName)->value, (unsigned) value);
        set_entity_text(world, text, label);
    }
}

static void gizmos_settings_apply(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity setting = it->entities[i];
        if (!zox_has(setting, SettingGizmo) || zox_has(setting, SettingUnsupported)) {
            continue;
        }
        const byte value = zox_getv(setting, SettingByte);
        sync_gizmo_setting_row(world, setting, value);
        if (zox_has(setting, SettingTerrainGizmos)) {
            set_bounds_gizmo_mode(world, &terrain_gizmo_mode, value);
        } else if (zox_has(setting, SettingCharacterGizmos)) {
            set_bounds_gizmo_mode(world, &character_gizmo_mode, value);
        } else if (zox_has(setting, SettingVodeGizmos)) {
            set_bounds_gizmo_mode(world, &vode_gizmo_mode, value);
        } else if (zox_has(setting, SettingLightGizmos)) {
            set_light_debug_systems(world, value);
        } else if (zox_has(setting, SettingGravityGizmos)) {
            set_gravity_gizmos(world, value);
        } else if (zox_has(setting, SettingIntersectGizmos)) {
            set_intersect_gizmos(world, value);
        }
    }
}

static void toggle_bones_gizmo_preset(ecs* world, ClickEventData event) {
    (void) event;
    const byte enabled = !render_bones;
    set_app_setting_byte(world, main_app, "Bone Gizmos", enabled);
    set_app_setting_byte(world, main_app, "Transparent Mesh", enabled);
    set_app_setting_byte(world, main_app, "Paint Weights", enabled);
}

static entity spawn_gizmos_window(ecs* world, entity player) {
    SpawnListElement elements[menu_options_tab_max + 1];
    char labels[menu_options_tab_max][128];
    entity settings[menu_options_tab_max];
    const byte count = menu_options_tab_elements(world, main_app, zox_id(SettingGizmo), elements, labels, settings);
    elements[count] = (SpawnListElement) {
        .text = "Bones Preset",
        .on_click = { toggle_bones_gizmo_preset }
    };
    entity rows[menu_options_tab_max + 1];
    const entity3 window = spawn_window_list(world, prefab_window, player, "Gizmos", 6 * ui_scale, 4 * ui_scale,
        (ClickEvent) { NULL }, 1, 0, 0, zox_alignment_centre, dbg_ui_alignment, byte2_single(2 * ui_scale),
        rows, elements, count + 1, 7);
    if (window.x) {
        zox_add(window.x, GizmosWindow);
        for (byte i = 0; i < count; i++) {
            zox_link(world, rows[i], SettingLink, settings[i]);
            zox_link(world, settings[i], GizmoSettingRow, rows[i]);
        }
    }
    return window.x;
}

static void zox_dbg_ui_gizmos(ecs* world, int32_t keycode) {
    if (keycode != zox_key_g || !zox_valid(dbg_player) || player_terminal_open(world, dbg_player)) {
        return;
    }
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    if (!zox_valid(canvas) || !zox_valid(main_app)) {
        return;
    }
    const entity window = zox_get_child_by_id(world, canvas, zox_id(GizmosWindow));
    if (window) {
        zox_delete(window);
    } else {
        spawn_gizmos_window(world, dbg_player);
    }
}

static void register_gizmos_settings(ecs* world) {
    zoxd_nf_tag(GizmosWindow);
    zoxd_nf_link(GizmoSettingRow);
    zoxd_nf_tag(SettingTerrainGizmos);
    zoxd_nf_tag(SettingCharacterGizmos);
    zoxd_nf_tag(SettingVodeGizmos);
    zoxd_nf_tag(SettingLightGizmos);
    zoxd_nf_tag(SettingGravityGizmos);
    zoxd_nf_tag(SettingIntersectGizmos);
    // Main thread: create debugger children for newly streamed targets.
    zox_system_1(bounds_debugger_system, zoxp_spawn, 0);
    zox_set_enabled(bounds_debugger_system, 0);
    zox_on_add(gizmos_settings_spawn, [none] apps.App, [none] core.Initialize);
    zox_on_add(gizmos_settings_apply, [in] settings.SettingByte, [none] core.Dirty);
}
#endif
