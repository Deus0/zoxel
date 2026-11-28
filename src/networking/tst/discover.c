// tst: network_discover, a browsing net player finds a room hosting on a host port, named, with its players
//  - a net room from its prefab on the first free host port (as net_host_room opens one), named, with an id
//  - a net player browsing (net_browse's, its host connection unset) asks who's hosting (broadcast and loopback),
//    the room answers, it lists it once (NetRoomsFound): its id, name, one player (the host), its port
//  - run: bash bsh/tst.sh network_discover
static entity zox_tst_net_discover_room = 0;
static entity zox_tst_net_discover_player = 0;
static int zox_tst_net_discover_port = 0;

byte zox_tst_network_discover_ready(ecs* world) {
    if (!zox_tst_net_discover_room) {
        zox_tst_network_begin();
        const int sock = open_host_socket(&zox_tst_net_discover_port);
        if (sock < 0) {
            return 1;
        }
        zox_tst_net_discover_room = spawn_net_room(world, zox_tst_net_discover_port);
        zox_setv(zox_tst_net_discover_room, SocketLink, sock);
        zox_setv(zox_tst_net_discover_room, NetRoomId, 4242);
        set_ZoxName(world, zox_tst_net_discover_room, "Tst Room");
        zox_tst_net_discover_player = spawn_net_player(world, 0, (byte4) { 0, 0, 0, 0 }, 0);
        return 0;
    }
    zox_tst_waiting = "the browsing player to list the room";
    const NetRoomsFound* found = zox_get(zox_tst_net_discover_player, NetRoomsFound);
    for (int i = 0; i < found->length; i++) {
        if (found->value[i].id == 4242) {
            return 1;
        }
    }
    return 0;
}

void zox_tst_network_discover_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_net_discover_room), "no host port was free");
    if (!zox_valid(zox_tst_net_discover_room)) return;
    const NetRoomsFound* found = zox_get(zox_tst_net_discover_player, NetRoomsFound);
    int listed = 0;
    const NetRoomInfo* room = NULL;
    for (int i = 0; i < found->length; i++) {
        if (found->value[i].id == 4242) {
            listed++;
            room = &found->value[i];
        }
    }
    zox_tst_check(listed == 1, "the room is listed [%i] times, expected once (heard on the lan and loopback)", listed);
    if (!room) return;
    zox_tst_check(strcmp(room->name, "Tst Room") == 0, "the room is named [%s], expected [Tst Room]", room->name);
    zox_tst_check(room->players == 1, "the room has [%i] players, expected the host alone", (int) room->players);
    zox_tst_check(room->port == zox_tst_net_discover_port, "the room is listed on port [%i], expected [%i]", room->port,
        zox_tst_net_discover_port);
}
