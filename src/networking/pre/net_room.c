entity spawn_prefab_net_room(ecs *world) {
    zox_prefab();
    zox_prefab_name("net_room");
    zox_add(e, NetRoom);
    zox_add(e, NetAddress);
    zox_add(e, NetPort);
    zox_setv(e, SocketLink, -1);
    zox_add(e, PacketReciever);
    zox_add(e, PacketSender);
    zox_add(e, PacketQueue);
    // reliable packets: sent until acked, repeats dropped
    zox_add(e, ReliableQueue);
    zox_setv(e, NetSequence, 1);
    zox_set(e, NetReceived, { });
    zox_setv(e, NetRoomId, 0);
    // the host's own transforms: their tick and when it last sent one
    zox_setv(e, NetTick, 0);
    zox_setv(e, NetSendTime, 0);
    return e;
}
