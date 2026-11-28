// tst: network_udp_loopback, a player's connect reaches a room, which makes a connection for the player's endpoint
//  - a net room and a net player from their prefabs, each on an ephemeral loopback port opened by socket_system
//  - the player sends a connect to its connection's target, the room's port
//  - packet_recieve_system queues it, net_connect_system spawns one net connection in the room, its target the
//    datagram's source: 127.0.0.1 and the player's bound port
//  - run: bash bsh/tst.sh network_udp_loopback
static byte zox_tst_net_loopback_stage = 0;
static entity zox_tst_net_loopback_room = 0;
static entity zox_tst_net_loopback_player = 0;
static byte zox_tst_net_loopback_sent = 0;

byte zox_tst_network_udp_loopback_ready(ecs* world) {
    if (zox_tst_net_loopback_stage < 3) {
        if (!zox_tst_network_spawn_ready(world, &zox_tst_net_loopback_stage, &zox_tst_net_loopback_room, &zox_tst_net_loopback_player, 1)) {
            return 0;
        }
        zox_tst_net_loopback_sent = zox_tst_network_send_connect(world, zox_tst_net_loopback_player);
        zox_tst_net_loopback_stage = 3;
        if (!zox_tst_net_loopback_sent) {
            return 1;
        }
    }
    zox_tst_waiting = "the room's connection for the player";
    entity connections[2];
    return zox_tst_network_connections(world, zox_tst_net_loopback_room, connections, 2) > 0;
}

void zox_tst_network_udp_loopback_check(ecs* world) {
    zox_tst_check(zox_tst_net_loopback_sent, "the player's connect wasn't sent");
    entity connections[4];
    const uint count = zox_tst_network_connections(world, zox_tst_net_loopback_room, connections, 4);
    zox_tst_check(count == 1, "the room has [%u] connections, expected one", count);
    if (!count) return;
    const byte4 ip = zox_getv(connections[0], TargetNetAddress);
    const int port = zox_getv(connections[0], TargetNetPort);
    const ushort player_port = zox_tst_network_port(world, zox_tst_net_loopback_player);
    zox_tst_check(byte4_equals(ip, zox_tst_network_loopback), "connection ip [%i.%i.%i.%i], expected [127.0.0.1]",
        ip.x, ip.y, ip.z, ip.w);
    zox_tst_check(port == player_port, "connection port [%i], expected the player's [%u]", port, (uint) player_port);
}
