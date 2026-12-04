void player_terminal_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(DeviceMode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(DeviceMode, device_mode);
        if (device_mode->value != zox_device_mode_keyboardmouse) {
            continue;
        }
        const entity canvas = zox_get_link(world, e, CanvasLink);
        if (!zox_valid(canvas)) {
            continue;
        }
        const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuTerminal));
        if (menu && zox_has(menu, TerminalJustClosed)) {
            zox_remove(menu, TerminalJustClosed);
        }
        const entity field = menu ? zox_get_child_by_id(world, menu, zox_id(TextInput)) : 0;
        byte toggle = 0;
        byte escape = 0;
        int scroll = 0;
        entity keyboards[zox_children_capacity];
        uint length = zox_get_children_by_id(world, e, keyboards, zox_children_capacity, zox_id(Keyboard));
        for (uint j = 0; j < length; j++) {
            entity e2 = keyboards[j];
            if (zox_has(e2, Disabled)) {
                continue;
            }
            if (!zox_has(e2, Keyboard)) {
                continue;
            }
            const Keyboard* keyboard = zox_get(e2, Keyboard);
            toggle |= keyboard->back_quote.pressed_this_frame;
            escape |= keyboard->escape.pressed_this_frame;
            scroll += keyboard->up.pressed_this_frame - keyboard->down.pressed_this_frame;
        }
        if (menu) {
            const byte hidden = zox_getv(menu, RenderDisabled);
            if (hidden && !toggle) {
                continue;
            }
            if (!hidden && (toggle || escape)) {
                if (field && input_field_focus == field) {
                    input_field_unfocus(world);
                }
                // The gameplay input phase still sees this frame's Escape press.
                zox_add(menu, TerminalJustClosed);
                set_children_render_disabled(world, menu, 1);
                terminal_restore_mouse(world, menu, e);
                continue;
            }
            if (hidden) {
                set_children_render_disabled(world, menu, 0);
                terminal_capture_mouse(world, menu, e);
            }
            if (scroll) {
                terminal_show_history(world, menu, zox_getv(menu, TerminalScroll) + scroll);
            }
            if (field && !input_field_focus) {
                input_field_set_focus(world, field);
            }
        } else if (toggle) {
            const entity panel = spawn_menu_terminal(world, canvas);
            if (panel) {
                zox_link(world, panel, PlayerLink, e);
                terminal_capture_mouse(world, panel, e);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(player_terminal_system);
