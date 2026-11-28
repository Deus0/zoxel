extern void delayed_open_game_menu(ecs*, entity);
// When player state changes, for player UI
//  - paused: the game paused, its pause menu's one for all (huds/fun/pause_canvas.c); a player's own game menus (Y,
//    R) its taskbar

void player_state_pause_ui(ecs* world, entity player, byte state) {
    byte dbg_log = 0;
    entity canvas = player_own_canvas(world, player);
    entity camera = zox_get_link(world, player, CameraLink);
    if (!zox_valid(canvas)) {
        zox_loge("Canvas is missing for Player [%s]", zox_getn(player));
        return;
    }
    if (!zox_valid(camera)) {
        zox_loge("Camera is missing for Player [%s]", zox_getn(player));
        return;
    }
    if (state == zox_player_state_pause_begin) {
        if (dbg_log) {
            zox_log("[%s] Begin: Disposing Game UIs", state == zox_player_state_pause_begin ? "PauseBegin" : "RespawnBegin");
        }
        // the touch buttons go while the game's paused; in its own menus their menus button closes them
        const entity pausing_game = zox_get_link(world, player, GameLink);
        const byte game_paused = zox_valid(pausing_game) && (zox_getv(pausing_game, GameState) == zox_game_state_paused ||
            zox_getv(pausing_game, GameStateTarget) == zox_game_state_paused);
        if (game_paused) {
            dispose_menu_game_touch(world, player);
        }
        // eased in, as the vignette (a set blur was undone by a resume's lerp still running)
        if (zox_has(camera, CameraBlur)) {
            zox_lerp_float(camera, CameraBlur, game_paused ? pause_game_blur : pause_blur, pause_fade_time);
        }
        trigger_canvas_half_fade(world, canvas, pause_fade_time, game_paused ? pause_game_fade_alpha : pause_fade_alpha, 1);
    } else if (state == zox_player_state_paused) {
        // the game paused (Start, Escape): its pause menu; else the player's game menus (Y, R), the game going on
        const entity game = zox_get_link(world, player, GameLink);
        if (zox_valid(game) && zox_getv(game, GameState) == zox_game_state_paused) {
            // the pause menu's one for all, on the shared canvas (game_state_pause_menu)
        } else if (game_ui_has_taskbar && !zox_valid(zox_get_child_by_id(world, canvas, zox_id(Taskbar)))) {
            spawn_taskbar(world, canvas);
            // the first game menu open for a gamepad (or a headset's hands) to select in; a mouse or touch clicks
            const byte mode = zox_has(player, DeviceMode) ? zox_getv(player, DeviceMode) : 0;
            if (mode != zox_device_mode_keyboardmouse && mode != zox_device_mode_touchscreen) {
                delay_event(world, &delayed_open_game_menu, player, 0.01f);
            }
        }
    } else if (state == zox_player_state_resume_begin) {
        entity pause_menu = zox_get_child_by_id(
            world,
            canvas,
            zox_id(MenuPaused));
        if (zox_valid(pause_menu)) {
            zox_delete(pause_menu);
        }
        entity taskbar = zox_get_child_by_id(
            world,
            canvas,
            zox_id(Taskbar));
        if (zox_valid(taskbar)) {
            zox_delete(taskbar);
        }
        // a navigator's game uis close with its menus (a mouse's stay, moved out of the way)
        const byte mode = zox_has(player, DeviceMode) ? zox_getv(player, DeviceMode) : 0;
        if (mode != zox_device_mode_keyboardmouse && mode != zox_device_mode_touchscreen) {
            close_game_uis(world, canvas);
        }
        // back from the darkness it faded to (the game's pause is darker than the game menus)
        const entity overlay = zox_get_child_by_id(world, canvas, zox_id(CanvasOverlay));
        const float dark = zox_valid(overlay) ? zox_getv(overlay, AnimateTargetFloat) : pause_fade_alpha;
        trigger_canvas_half_fade(world, canvas, pause_fade_time, dark > 0 ? dark : pause_fade_alpha, 0);
    }
    // play begin: its camera's blur eases back (camera_player_state_event)
}
