// tst: network_transform_relay, a peer's transform reaches the room and the other peers, never back to it, never stale
//  - a net room and two net players from their prefabs, joined (ids 1 and 2)
//  - player 1 sends a transform (tick 6): the room's peer 1 and player 2's peer 1 take its position, player 1 has no
//    peer of itself (no echo)
//  - then a stale one (tick 3, elsewhere) and a broken one: dropped by the room, never relayed to player 2
//  - run: bash bsh/tst.sh network_transform_relay
static byte zox_tst_net_relay_stage = 0;
static entity zox_tst_net_relay_room = 0;
static entity zox_tst_net_relay_players[2] = { 0, 0 };
static byte zox_tst_net_relay_stale_queued = 0;     // the room queued the stale one (so it was read)
static byte zox_tst_net_relay_stale_relayed = 0;    // player 2 got a stale one
static const float3 zox_tst_net_relay_at = { 1, 2, 3 };
static const float3 zox_tst_net_relay_stale_at = { 9, 9, 9 };

byte zox_tst_network_transform_relay_ready(ecs* world) {
    if (zox_tst_net_relay_stage < 4) {
        if (!zox_tst_netpeers_joined_ready(world, &zox_tst_net_relay_stage, &zox_tst_net_relay_room, zox_tst_net_relay_players, 2)) {
            return 0;
        }
    }
    const entity sender = zox_tst_net_relay_players[0];
    const entity watcher = zox_tst_net_relay_players[1];
    const entity watched = zox_tst_netpeers_peer(world, watcher, 1);
    if (zox_tst_net_relay_stage == 4) {
        zox_tst_waiting = "player 2 to hear of player 1";
        if (!watched) {
            return 0;
        }
        zox_tst_netpeers_send_transform(world, sender, 1, 6, zox_tst_net_relay_at);
        zox_tst_net_relay_stage = 5;
        return 0;
    }
    if (zox_tst_net_relay_stage == 5) {
        zox_tst_waiting = "player 1's transform relayed to player 2";
        if (zox_getv(watched, NetTick) != 6) {
            return 0;
        }
        zox_tst_netpeers_send_transform(world, sender, 1, 3, zox_tst_net_relay_stale_at);
        const byte broken[] = { zox_packet_transform, 1, 9, 0, 0, 0 };   // its tick and no position
        zox_tst_network_player_send(world, sender, broken, (int) sizeof(broken));
        zox_tst_net_relay_stage = 6;
        return 0;
    }
    // the stale one through the room's queue, then gone from it
    const PacketQueue* queue = zox_get(zox_tst_net_relay_room, PacketQueue);
    byte queued = 0;
    for (size_t i = 0; i < queue->count; i++) {
        queued |= queue->ptr[i].type == zox_packet_transform;
    }
    zox_tst_net_relay_stale_queued |= queued;
    const PacketQueue* watcher_queue = zox_get(watcher, PacketQueue);
    for (size_t i = 0; i < watcher_queue->count; i++) {
        const PacketUpdate* update = &watcher_queue->ptr[i];
        byte id;
        uint tick;
        float3 position;
        float4 rotation;
        if (update->type == zox_packet_transform && net_read_transform(update, &id, &tick, &position, &rotation) &&
            tick == 3)
        {
            zox_tst_net_relay_stale_relayed = 1;
        }
    }
    zox_tst_waiting = "the stale transform to be read and dropped";
    return zox_tst_net_relay_stale_queued && !queued;
}

void zox_tst_network_transform_relay_check(ecs* world) {
    const entity room_peer = zox_tst_netpeers_peer(world, zox_tst_net_relay_room, 1);
    const entity watched = zox_tst_netpeers_peer(world, zox_tst_net_relay_players[1], 1);
    zox_tst_check(room_peer && watched, "the room or player 2 has no peer 1");
    if (!room_peer || !watched) return;
    const float3 at = zox_tst_net_relay_at;
    const float3 room_at = zox_getv(room_peer, NetPosition);
    const float3 watched_at = zox_getv(watched, NetPosition);
    zox_tst_check(float3_equals(room_at, at), "the room's peer 1 is at [%f %f %f], expected [1 2 3] (the stale one dropped)",
        room_at.x, room_at.y, room_at.z);
    zox_tst_check(float3_equals(watched_at, at), "player 2's peer 1 is at [%f %f %f], expected [1 2 3]",
        watched_at.x, watched_at.y, watched_at.z);
    zox_tst_check(zox_getv(room_peer, NetTick) == 6, "the room's peer 1 is at tick [%u], expected [6]",
        zox_getv(room_peer, NetTick));
    zox_tst_check(!zox_tst_net_relay_stale_relayed, "the stale transform was relayed to player 2");
    zox_tst_check(!zox_tst_netpeers_peer(world, zox_tst_net_relay_players[0], 1), "player 1 has a peer of itself (an echo)");
}
