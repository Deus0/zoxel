// a player's navigators (its gamepad, a headset's hand) are off while it plays: the stick moves it, not a selection
//  round the action bar (NavigatorDisabled, the navigation systems skip them); on in its menus, a dialogue, a bed, death
//  - turned off, its selection's cleared: in game nothing's selected, its next menus select their first element
void player_state_navigators(ecs* world, entity player, byte state) {
    const byte disabled = state == zox_player_state_play_trigger || state == zox_player_state_play_begin ||
        state == zox_player_state_playing;
    entity devices[zox_children_capacity];
    const uint length = zox_get_children_by_id(world, player, devices, zox_children_capacity, zox_id(DeviceNavigator));
    for (uint i = 0; i < length; i++) {
        const entity e = devices[i];
        if (disabled == zox_has(e, NavigatorDisabled)) {
            continue;
        }
        if (disabled) {
            zox_add(e, NavigatorDisabled);
            raycaster_select_element(world, e, 0);
        } else {
            zox_remove(e, NavigatorDisabled);
        }
    }
}
