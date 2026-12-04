#include "body_follow.c"
#include "join_game.c"
#include "host_game.c"
#include "pair.c"
#include "voxels.c"

void zox_tsts_controllers_net() {
    zox_tst_add("network_body_follow", zox_tst_network_body_follow_ready, zox_tst_network_body_follow_check, 10);
    zox_tst_set_setup("network_body_follow", NULL, 1);
    zox_tst_add("network_join_game", zox_tst_network_join_game_ready, zox_tst_network_join_game_check, 60);
    zox_tst_set_setup("network_join_game", NULL, 1);
    // in a game (autostart): the player hosts it
    zox_tst_add("network_host_game", zox_tst_network_host_game_ready, zox_tst_network_host_game_check, 60);
    zox_tst_add("network_voxels", zox_tst_network_voxels_ready, zox_tst_network_voxels_check, 60);
    // two processes (bsh/tst.sh paired_tests): the host in a game, its client from the menus
    zox_tst_add("network_pair", zox_tst_network_pair_ready, zox_tst_network_pair_check, 120);
    zox_tst_set_game("network_pair");
    zox_tst_add("network_pair_client", zox_tst_network_pair_client_ready, zox_tst_network_pair_client_check, 120);
    zox_tst_set_setup("network_pair_client", NULL, 1);
    zox_tst_set_game("network_pair_client");
}
