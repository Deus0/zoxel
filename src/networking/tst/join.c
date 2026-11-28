// tst: network_room_join, net players joining a room are welcomed with their peer ids, and hear of each other
//  - a net room and two net players from their prefabs, joined one after the other (reliable joins, a seed each)
//  - the room has a peer for each, ids 1 and 2, each with the seed it joined with, at its endpoint
//  - each player is NetJoined with its id, and has heard of the other (a peer, reliable, with its seed)
//  - run: bash bsh/tst.sh network_room_join
static byte zox_tst_net_join_stage = 0;
static entity zox_tst_net_join_room = 0;
static entity zox_tst_net_join_players[2] = { 0, 0 };

byte zox_tst_network_room_join_ready(ecs* world) {
    if (!zox_tst_netpeers_joined_ready(world, &zox_tst_net_join_stage, &zox_tst_net_join_room, zox_tst_net_join_players, 2)) {
        return 0;
    }
    // the first hears of the second through the room
    zox_tst_waiting = "each player to hear of the other";
    return zox_tst_netpeers_peer(world, zox_tst_net_join_players[0], 2) && zox_tst_netpeers_peer(world, zox_tst_net_join_players[1], 1);
}

void zox_tst_network_room_join_check(ecs* world) {
    const entity room = zox_tst_net_join_room;
    zox_tst_check(zox_tst_netpeers_count(world, room) == 2, "the room has [%u] peers, expected two",
        zox_tst_netpeers_count(world, room));
    for (int i = 0; i < 2; i++) {
        const entity player = zox_tst_net_join_players[i];
        const byte id = i + 1;
        zox_tst_check(zox_getv(player, NetPeerId) == id, "player [%i] was given id [%i], expected [%i]", i,
            zox_getv(player, NetPeerId), id);
        // the other's seed, as it joined with
        const entity other = zox_tst_netpeers_peer(world, player, i ? 1 : 2);
        zox_tst_check(other && zox_getv(other, Seed) == 1000 + !i, "player [%i] heard of the other with seed [%lld], expected [%i]",
            i, other ? (long long) zox_getv(other, Seed) : 0ll, 1000 + !i);
        const entity peer = zox_tst_netpeers_peer(world, room, id);
        zox_tst_check(peer, "the room has no peer [%i]", id);
        if (!peer) continue;
        zox_tst_check(zox_getv(peer, Seed) == 1000 + i, "peer [%i]'s seed [%lld], expected [%i]", id,
            (long long) zox_getv(peer, Seed), 1000 + i);
        zox_tst_check(zox_getv(peer, TargetNetPort) == zox_tst_network_port(world, player),
            "peer [%i] is at port [%i], expected its player's [%u]", id, zox_getv(peer, TargetNetPort),
            (uint) zox_tst_network_port(world, player));
        // no peer for itself
        zox_tst_check(!zox_tst_netpeers_peer(world, player, id), "player [%i] has a peer of itself", i);
    }
}
