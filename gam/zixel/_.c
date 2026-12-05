#include "eve/_.c"

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "zixel";
    add_hook_on_boot(on_boot_game_ui);
    zox_events_zixel(world);
    zox_game_type = zox_game_mode_2D;
    zox_game_camera_mode = zox_camera_state_2D;
    menu_sky_color = (color_rgb) { 33, 33, 166 };
    menu_sky_bottom_color = (color_rgb) { 33, 33, 166 };
    game_sky_color = (color_rgb) { 22, 177, 33 };
    game_sky_bottom_color = (color_rgb) { 22, 177, 33 };
    // viewport_clear_color = menu_sky_bottom_color;
    // set_prefab_debug_label(world, &get_label_character2_player);
    // add_hook_on_boot(spawn_weather);
}
