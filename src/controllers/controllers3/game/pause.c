// Player presses input which pauses game (Start, Escape, Enter) or opens its own game menus (Y, R: the game going on)
// NOTE: Must be paused or playing state to toggle pause!
void player_pause_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    zox_sys_in(PlayerStateDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        zox_sys_i(PlayerStateDirty, dirty);
        if (dirty->value) {
            continue;
        }
        if (!(state->value == zox_player_state_playing || state->value == zox_player_state_paused)) {
            continue;
        }
        entity game = zox_get_parent(world, e);
        if (!zox_valid(game)) {
            continue;
        }
        byte game_state = zox_getv(game, GameState);
        if (!(game_state == zox_game_state_playing || game_state == zox_game_state_paused)) {
            continue;
        }
        byte did_toggle_pause = 0;
        byte did_toggle_menu = 0;
        entity devices[zox_children_capacity];
        uint length = zox_get_children_by_id(world, e, devices, zox_children_capacity, zox_id(Device));
        for (uint j = 0; j < length; j++) {
            entity e2 = devices[j];
            if (zox_has(e2, Disabled)) {
                continue;
            }
            uint children_capacity = zox_children_capacity;
            entity children[children_capacity];
            uint children_length = zox_get_children(world, e2, children, children_capacity);
            for (uint k = 0; k < children_length; k++) {
                entity e3 = children[k];
                if (zox_has(e3, Disabled)) {
                    continue;
                }
                if (zox_has(e3, ZeviceButton)) {
                    byte type = zox_getv(e3, DeviceButtonType);
                    if (type == zox_btn_start || type == zox_btn_y) {
                        byte value = zox_getv(e3, ZeviceButton);
                        if (devices_get_pressed_this_frame(value)) {
                            did_toggle_pause |= type == zox_btn_start;
                            did_toggle_menu |= type == zox_btn_y;
                        }
                    }
                }
            }
            if (zox_has(e2, Keyboard) && !player_terminal_open(world, e)) {
                const Keyboard* keyboard = zox_get(e2, Keyboard);
                if (keyboard->escape.pressed_this_frame ||
                    keyboard->enter.pressed_this_frame) {
                    did_toggle_pause = 1;
                    break;
                }
                if (keyboard->r.pressed_this_frame) {
                    did_toggle_menu = 1;
                }
            }
        }
        // the player's own game menus (Y, R), the game going on: into its menu state and out
        if (did_toggle_menu && !did_toggle_pause) {
            toggle_game_menus(world, e);
            continue;
        }
        // the game paused (Start, Escape), for every player: by the game's state (a player in its menus is paused)
        if (did_toggle_pause) {
            byte is_paused = game_state == zox_game_state_paused;
            zox_setv(game, GameStateTarget,
                is_paused ?
                    zox_game_state_playing :
                    zox_game_state_paused);
            if (dbg_log) {
                zox_log("Toggling Pause with state [%i] Game Pausing? [%i]", state->value, is_paused);
            }
        }
    }

    zox_sys_on_end();
} zoxd_system(player_pause_system);
