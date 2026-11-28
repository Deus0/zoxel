// tst: network_room_reconnect, an endpoint that connects twice keeps its one connection in the room
//  - a net room and a net player from their prefabs; the player connects, then connects again
//  - the second connect goes through the room's PacketQueue (seen in it, then drained) and net_connect_system finds
//    the player's connection by ip and port, so it answers a reconnect and spawns no second one
//  - run: bash bsh/tst.sh network_room_reconnect
static byte zox_tst_net_reconnect_stage = 0;
static entity zox_tst_net_reconnect_room = 0;
static entity zox_tst_net_reconnect_player = 0;
static entity zox_tst_net_reconnect_first = 0;
static byte zox_tst_net_reconnect_sent = 0;

byte zox_tst_network_room_reconnect_ready(ecs* world) {
    if (zox_tst_net_reconnect_stage < 3) {
        if (!zox_tst_network_spawn_ready(world, &zox_tst_net_reconnect_stage, &zox_tst_net_reconnect_room, &zox_tst_net_reconnect_player, 1)) {
            return 0;
        }
        zox_tst_net_reconnect_sent = zox_tst_network_send_connect(world, zox_tst_net_reconnect_player);
        zox_tst_net_reconnect_stage = 3;
        if (!zox_tst_net_reconnect_sent) {
            return 1;
        }
    }
    const PacketQueue* queue = zox_get(zox_tst_net_reconnect_room, PacketQueue);
    if (zox_tst_net_reconnect_stage == 3) {
        zox_tst_waiting = "the room's connection for the player";
        zox_tst_net_reconnect_first = zox_tst_network_connection_of(world, zox_tst_net_reconnect_room, zox_tst_net_reconnect_player);
        // the first connect drained from the queue too, so the second is the only one seen next
        if (!zox_tst_net_reconnect_first || queue->count) {
            return 0;
        }
        zox_tst_net_reconnect_sent = zox_tst_network_send_connect(world, zox_tst_net_reconnect_player);
        zox_tst_net_reconnect_stage = 4;
        return !zox_tst_net_reconnect_sent;
    }
    if (zox_tst_net_reconnect_stage == 4) {
        zox_tst_waiting = "the second connect in the room's queue";
        if (!queue->count) {
            return 0;
        }
        zox_tst_net_reconnect_stage = 5;
    }
    zox_tst_waiting = "the second connect to drain from the room's queue";
    return queue->count == 0;
}

void zox_tst_network_room_reconnect_check(ecs* world) {
    zox_tst_check(zox_tst_net_reconnect_sent, "the player's connects weren't sent");
    entity connections[4];
    const uint count = zox_tst_network_connections(world, zox_tst_net_reconnect_room, connections, 4);
    zox_tst_check(count == 1, "the room has [%u] connections after a reconnect, expected one", count);
    zox_tst_check(zox_tst_network_connection_of(world, zox_tst_net_reconnect_room, zox_tst_net_reconnect_player) ==
        zox_tst_net_reconnect_first, "the player's connection changed on reconnect");
}
