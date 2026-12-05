byte mrpenguin_mode = 0;
// TODO: Generate Block + Model + Colors in Biomes themselves (single point of edit)
#include "fun/_.c"
#include "set/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "zoxel";
    zox_systems_zoxel(world);
    add_hook_on_boot(on_boot_game_ui);
    add_hook_on_boot(spawn_weather);
    add_hook_on_boot(spawn_menu_music);
    // Initial Zoxel Settings
    initialize_zoxel_settings(world);
    add_hook_spawn_prefabs(zox_events_zoxel);
    add_hook_spawn_prefabs(prefab_characters3_add_voxels);  // its characters walk voxel terrain
#ifdef zox_tests
    zox_tsts_zoxel(world);
#endif
}
