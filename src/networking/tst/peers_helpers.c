// joins a test player to its room (its connection's target), reliably: a seed of its own
static byte zox_tst_netpeers_join(ecs* world, entity player, entity room, lint seed) {
    return net_send_join(world, player, zox_tst_network_loopback, zox_tst_network_port(world, room), seed);
}

static uint zox_tst_netpeers_count(ecs* world, entity e) {
    entity peers[zox_net_peers_max];
    return zox_valid(e) ? net_peers(world, e, peers, zox_net_peers_max) : 0;
}

// a net player's peer with an id, 0 if it hasn't heard of one
static entity zox_tst_netpeers_peer(ecs* world, entity e, byte id) {
    entity peers[zox_net_peers_max];
    const uint count = net_peers(world, e, peers, zox_net_peers_max);
    return net_peer_by_id(world, peers, count, id);
}

// sends a transform from a test player's socket to its room
static byte zox_tst_netpeers_send_transform(ecs* world, entity player, byte id, uint tick, float3 position) {
    PacketWriter w = net_transform_packet(id, tick, position, float4_identity);
    return zox_tst_network_player_send(world, player, w.data, w.size);
}

// spawns a room and players, joins them one at a time (each welcomed before the next asks): stage 3 on, then 4 once
//  all are in
static byte zox_tst_netpeers_joined_ready(ecs* world, byte* stage, entity* room, entity* players, int count) {
    if (*stage < 3) {
        if (!zox_tst_network_spawn_ready(world, stage, room, players, count)) {
            return 0;
        }
        *stage = 3;
    }
    for (int i = 0; i < count; i++) {
        if (zox_has(players[i], NetJoined)) {
            continue;
        }
        zox_tst_waiting = "a test player to be welcomed into the room";
        // asked once: its host connection's NetLastSeen, set when it asks (net_join_room's way)
        const entity host = net_host_connection(world, players[i]);
        if (!zox_has(host, NetLastSeen)) {
            zox_setv(host, NetLastSeen, zox_net_clock());
            zox_tst_netpeers_join(world, players[i], *room, 1000 + i);
        }
        return 0;
    }
    *stage = 4;
    return 1;
}
