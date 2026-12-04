// NOTE: Allows player to fly up or down when flymode is active
void player_fly_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    zox_sys_in(DeviceMode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        zox_sys_i(DeviceMode, mode);
        if (state->value != zox_player_state_playing) {
            continue;
        }
        entity character = zox_get_link(world, e, CharacterLink);
        if (!zox_valid(character) || !zox_has(character, Character3)) {
            continue;
        }
        if (zox_has(character, DisableMovement) || !zox_has(character, FlyMode)) {
            continue;
        }
        byte flying = zox_getv(character, FlyMode);
        if (!flying) {
            continue;
        }
        entity camera = zox_get_link(world, character, CameraLink);
        byte camera_mode = zox_valid(camera) ?
            zox_getv(camera, CameraState) :
            zox_camera_state_first_person;
        if (camera_mode == zox_camera_state_free) {
            continue;
        }
        float input = 0;
        entity devices[zox_children_capacity];
        uint length = zox_get_children_by_id(world, e, devices, zox_children_capacity, zox_id(Device));
        for (uint j = 0; j < length; j++) {
            entity e2 = devices[j];
            if (zox_has(e2, Disabled)) {
                continue;
            }
            if (mode->value == zox_device_mode_keyboardmouse && (zox_has(e2, Keyboard) && !player_terminal_open(world, e))) {
                const Keyboard* keyboard = zox_get(e2, Keyboard);
                if (keyboard->q.is_pressed) input -= fly_run_acc_y;
                if (keyboard->e.is_pressed) input += fly_run_acc_y;
            }
        }
        if (input) {
            zox_muter(character, Acceleration3D, acc);
            acc->value.y += input;
        }
    }
    zox_sys_on_end();
} zoxd_system(player_fly_system);
