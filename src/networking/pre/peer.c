// another player in a room: on the host each client's connection (its endpoint, TargetNetAddress), on a client each
//  one the host told it of; its streamed transform (NetPosition, NetRotation)
entity spawn_prefab_net_peer(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("net_peer");
    zox_add(e, NetPeer);
    zox_setv(e, NetPeerId, 0);
    zox_setv(e, Seed, 0);
    zox_setv(e, NetTick, 0);
    zox_setv(e, NetLastSeen, 0);
    zox_setv(e, NetPosition, float3_zero);
    zox_setv(e, NetRotation, float4_identity);
    return e;
}

