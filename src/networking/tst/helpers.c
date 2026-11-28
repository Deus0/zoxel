// Shared helpers for the networking tests: rooms and players are spawned from the module's prefabs (spawn_net_room,
// spawn_net_player) on port 0, so the OS picks a free port, and socket_system opens their sockets. Packets go out of a
// player's socket to its connection's target, and the room's systems receive, queue and answer them.
static const byte4 zox_tst_network_loopback = { 127, 0, 0, 1 };

// windows needs WSAStartup, which on_boot_networking only does when online; turns off the fake sender's random packets
static void zox_tst_network_begin() {
#ifdef zox_windows
    initialize_windows_sockets();
#endif
    zox_net_fake_sends = 0;
}

// the socket socket_system opened for a room or player, -1 until then
static int zox_tst_network_socket(ecs* world, entity e) {
    if (!zox_valid(e) || !zox_has(e, SocketLink)) {
        return -1;
    }
    return zox_getv(e, SocketLink);
}

// the port the OS bound a socket to, 0 if it isn't bound
static ushort zox_tst_network_socket_port(int sock) {
    if (sock < 0) {
        return 0;
    }
    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    socklen_t address_length = sizeof(address);
    if (getsockname(sock, (struct sockaddr*) &address, &address_length) < 0) {
        return 0;
    }
    return ntohs(address.sin_port);
}

// the bound port of an entity's socket, 0 until socket_system opens it
static ushort zox_tst_network_port(ecs* world, entity e) {
    return zox_tst_network_socket_port(zox_tst_network_socket(world, e));
}

// a player on its own port, its connection targeting the room on loopback
static entity zox_tst_network_spawn_player(ecs* world, entity room) {
    return spawn_net_player(world, 0, zox_tst_network_loopback, zox_tst_network_port(world, room));
}

// sends a packet out of a player's socket to its connection's target, as fake_packet_send_system does
static byte zox_tst_network_player_send(ecs* world, entity player, const byte* packet, int size) {
    const int sock = zox_tst_network_socket(world, player);
    const entity connection = zox_get_child_by_id(world, player, zox_id(NetConnection));
    if (sock < 0 || !zox_valid(connection)) {
        return 0;
    }
    struct sockaddr_in target = byte4_to_ip(zox_getv(connection, TargetNetAddress), zox_getv(connection, TargetNetPort));
    return send_packet(sock, packet, size, &target) == size;
}

static byte zox_tst_network_send_connect(ecs* world, entity player) {
    const byte packet[] = { zox_packet_connect };
    return zox_tst_network_player_send(world, player, packet, (int) sizeof(packet));
}

// the connections net_connect_system spawned in a room, one per endpoint that connected
static uint zox_tst_network_connections(ecs* world, entity room, entity* connections, uint capacity) {
    return zox_get_children_by_id(world, room, connections, capacity, zox_id(NetConnection));
}

// the room's connection for a player's endpoint (loopback and the player's bound port), 0 if none
static entity zox_tst_network_connection_of(ecs* world, entity room, entity player) {
    const ushort port = zox_tst_network_port(world, player);
    entity connections[8];
    const uint count = zox_tst_network_connections(world, room, connections, 8);
    for (uint i = 0; i < count; i++) {
        if (byte4_equals(zox_getv(connections[i], TargetNetAddress), zox_tst_network_loopback) &&
            zox_getv(connections[i], TargetNetPort) == port) {
            return connections[i];
        }
    }
    return 0;
}

// waits, through a stage, for a room and its players' sockets to open: stage 0 spawns the room, 1 its players
//  - returns 1 once every socket is open
static byte zox_tst_network_spawn_ready(ecs* world, byte* stage, entity* room, entity* players, int count) {
    if (*stage == 0) {
        zox_tst_network_begin();
        *room = spawn_net_room(world, 0);
        *stage = 1;
    }
    if (*stage == 1) {
        zox_tst_waiting = "the net room's socket to open";
        if (!zox_tst_network_port(world, *room)) {
            return 0;
        }
        for (int i = 0; i < count; i++) {
            players[i] = zox_tst_network_spawn_player(world, *room);
        }
        *stage = 2;
    }
    zox_tst_waiting = "the net players' sockets to open";
    for (int i = 0; i < count; i++) {
        if (!zox_tst_network_port(world, players[i])) {
            return 0;
        }
    }
    return 1;
}
