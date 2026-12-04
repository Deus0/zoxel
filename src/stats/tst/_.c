#include "id_window.c"
#include "statbars_hide.c"
#include "window_toggle.c"
#include "regen.c"
#include "player_respawn.c"

void zox_tsts_stats(ecs* world) {
    zox_tsts_id_window(world);
    zox_tsts_statbars_hide(world);
    zox_tsts_window_toggle(world);
    zox_tst_add("sleep_regen", zox_tst_sleep_regen_ready, zox_tst_sleep_regen_check, 30);
    zox_tst_set_setup("sleep_regen", zox_tst_world_setup, 1);
    zox_tsts_player_respawn(world);
}
