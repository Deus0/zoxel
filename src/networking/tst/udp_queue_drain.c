// tst: network_udp_queue_drain, every datagram queued on a room's socket is drained in one frame, in order
//  - a net room and two net players from their prefabs; in one frame player a sends a message then a connect, and
//    player b a connect
//  - packet_recieve_system reads the message whole, so the connect behind it is still there: the room makes a
//    connection for each player, on each one's port, and its socket is empty afterwards
//  - run: bash bsh/tst.sh network_udp_queue_drain
static byte zox_tst_net_drain_stage = 0;
static entity zox_tst_net_drain_room = 0;
static entity zox_tst_net_drain_players[2] = { 0, 0 };
static byte zox_tst_net_drain_sent = 0;

byte zox_tst_network_udp_queue_drain_ready(ecs* world) {
    if (zox_tst_net_drain_stage < 3) {
        if (!zox_tst_network_spawn_ready(world, &zox_tst_net_drain_stage, &zox_tst_net_drain_room, zox_tst_net_drain_players, 2)) {
            return 0;
        }
        const byte message[] = { zox_packet_msg, 1, 0, 2, 'O', 'K' };   // reliable: its sequence, 1
        zox_tst_net_drain_sent =
            zox_tst_network_player_send(world, zox_tst_net_drain_players[0], message, (int) sizeof(message)) &&
            zox_tst_network_send_connect(world, zox_tst_net_drain_players[0]) &&
            zox_tst_network_send_connect(world, zox_tst_net_drain_players[1]);
        zox_tst_net_drain_stage = 3;
        if (!zox_tst_net_drain_sent) {
            return 1;
        }
    }
    zox_tst_waiting = "the room's connections for both players";
    entity connections[4];
    return zox_tst_network_connections(world, zox_tst_net_drain_room, connections, 4) >= 2;
}

void zox_tst_network_udp_queue_drain_check(ecs* world) {
    zox_tst_check(zox_tst_net_drain_sent, "the players' packets weren't sent");
    entity connections[4];
    const uint count = zox_tst_network_connections(world, zox_tst_net_drain_room, connections, 4);
    zox_tst_check(count == 2, "the room has [%u] connections, expected two", count);
    for (int i = 0; i < 2; i++) {
        zox_tst_check(zox_tst_network_connection_of(world, zox_tst_net_drain_room, zox_tst_net_drain_players[i]),
            "no connection for player [%i] on port [%u]", i, (uint) zox_tst_network_port(world, zox_tst_net_drain_players[i]));
    }
    // nothing left behind: a packet read short would leave its tail queued, or swallow the one after it
    struct sockaddr_in from;
    memset(&from, 0, sizeof(from));
    const byte left = peek_at_packet(zox_tst_network_socket(world, zox_tst_net_drain_room), &from, 0);
    zox_tst_check(left == 0, "the room's socket still holds a packet [%i]", (int) left);
}
