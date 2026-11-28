// tst: network_peer_leave, a peer leaving is gone from the room and from every other peer
//  - a net room and two net players from their prefabs, joined (ids 1 and 2), each heard of the other
//  - player 1 says it's leaving (zox_packet_leave, sent a few times): the room deletes its peer 1 and tells player 2
//    (peer left, reliable), whose peer 1 goes
//  - run: bash bsh/tst.sh network_peer_leave
static byte zox_tst_net_leave_stage = 0;
static entity zox_tst_net_leave_room = 0;
static entity zox_tst_net_leave_players[2] = { 0, 0 };

byte zox_tst_network_peer_leave_ready(ecs* world) {
    if (zox_tst_net_leave_stage < 4) {
        if (!zox_tst_netpeers_joined_ready(world, &zox_tst_net_leave_stage, &zox_tst_net_leave_room, zox_tst_net_leave_players, 2)) {
            return 0;
        }
    }
    const entity leaver = zox_tst_net_leave_players[0];
    const entity stayer = zox_tst_net_leave_players[1];
    if (zox_tst_net_leave_stage == 4) {
        zox_tst_waiting = "player 2 to hear of player 1";
        if (!zox_tst_netpeers_peer(world, stayer, 1)) {
            return 0;
        }
        const entity host = net_host_connection(world, leaver);
        net_send_goodbye(zox_tst_network_socket(world, leaver), zox_packet_leave, zox_getv(host, TargetNetAddress),
            zox_getv(host, TargetNetPort));
        zox_tst_net_leave_stage = 5;
        return 0;
    }
    zox_tst_waiting = "player 1 gone from the room and player 2";
    return !zox_tst_netpeers_peer(world, zox_tst_net_leave_room, 1) && !zox_tst_netpeers_peer(world, stayer, 1);
}

void zox_tst_network_peer_leave_check(ecs* world) {
    zox_tst_check(zox_tst_netpeers_count(world, zox_tst_net_leave_room) == 1, "the room has [%u] peers, expected one",
        zox_tst_netpeers_count(world, zox_tst_net_leave_room));
    zox_tst_check(zox_tst_netpeers_peer(world, zox_tst_net_leave_room, 2), "the room lost peer 2 too");
}
