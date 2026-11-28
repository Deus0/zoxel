entity spawn_prefab_net_player(ecs *world) {
    zox_prefab();
    zox_prefab_name("net_player");
    zox_add(e, NetPlayer);
    zox_add(e, PacketReciever);
    zox_add(e, PacketSender);
    zox_add(e, NetAddress);
    // these are linked
    zox_add(e, NetPort);
    zox_setv(e, SocketLink, -1);
    // zox_add(e, TargetNetAddress);
    // zox_add(e, TargetNetPort);
    zox_add(e, PacketQueue);
    // reliable packets: sent until acked, repeats dropped
    zox_add(e, ReliableQueue);
    zox_setv(e, NetSequence, 1);
    zox_set(e, NetReceived, { });
    // its id in the room it joined, its transforms' tick and when it last sent one (or a discover)
    zox_setv(e, NetPeerId, 0);
    zox_setv(e, NetTick, 0);
    zox_setv(e, NetSendTime, 0);
    zox_add(e, NetRoomsFound);   // the rooms it heard of, browsing
    return e;
}