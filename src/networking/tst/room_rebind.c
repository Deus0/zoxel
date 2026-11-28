// tst: network_room_rebind, a room's UDP port is free again once the room is deleted
//  - a net room from its prefab on port 0 (the OS picks one), opened by socket_system
//  - deleting it closes its socket (SocketLink's destroy observer), so a second room spawned on the same port opens
//  - run: bash bsh/tst.sh network_room_rebind
static byte zox_tst_net_rebind_stage = 0;
static entity zox_tst_net_rebind_room = 0;
static entity zox_tst_net_rebind_room_2 = 0;
static ushort zox_tst_net_rebind_port = 0;

byte zox_tst_network_room_rebind_ready(ecs* world) {
    if (zox_tst_net_rebind_stage == 0) {
        zox_tst_network_begin();
        zox_tst_net_rebind_room = spawn_net_room(world, 0);
        zox_tst_net_rebind_stage = 1;
    }
    if (zox_tst_net_rebind_stage == 1) {
        zox_tst_waiting = "the first net room's socket to open";
        zox_tst_net_rebind_port = zox_tst_network_port(world, zox_tst_net_rebind_room);
        if (!zox_tst_net_rebind_port) {
            return 0;
        }
        zox_delete(zox_tst_net_rebind_room);
        zox_tst_net_rebind_room_2 = spawn_net_room(world, zox_tst_net_rebind_port);
        zox_tst_net_rebind_stage = 2;
    }
    // if the first socket stayed open, the bind fails every frame and this times out
    zox_tst_waiting = "the second net room's socket to open on the first's port";
    return zox_tst_network_socket(world, zox_tst_net_rebind_room_2) >= 0;
}

void zox_tst_network_room_rebind_check(ecs* world) {
    zox_tst_check(!zox_valid(zox_tst_net_rebind_room), "the first room wasn't deleted");
    const ushort port = zox_tst_network_port(world, zox_tst_net_rebind_room_2);
    zox_tst_check(port == zox_tst_net_rebind_port, "the second room is on port [%u], expected [%u]",
        (uint) port, (uint) zox_tst_net_rebind_port);
}
