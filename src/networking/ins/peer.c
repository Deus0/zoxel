// another player in a room, a child of its room (on the host) or net player (on a client)
//  - ip and port: where it sends from (the host's, on a client: all its peers' packets come through the host)
entity spawn_net_peer(ecs* world, entity parent, byte peer_id, lint seed, byte4 ip, int port) {
    zox_instance(prefab_net_peer);
    zox_name("net_peer");
    zox_setv(e, NetPeerId, peer_id);
    zox_setv(e, Seed, seed);
    zox_setv(e, TargetNetAddress, ip);
    zox_setv(e, TargetNetPort, port);
    zox_setv(e, NetLastSeen, zox_net_clock());
    zox_set_parent(world, e, parent);
    return e;
}

