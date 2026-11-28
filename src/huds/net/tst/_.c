#include "helpers.c"
#include "menu_rooms.c"

void zox_tsts_huds_net() {
    zox_tst_add("network_menu_rooms", zox_tst_network_menu_rooms_ready, zox_tst_network_menu_rooms_check, 15);
    zox_tst_set_setup("network_menu_rooms", NULL, 1);
}
