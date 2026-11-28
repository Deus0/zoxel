/*
 * +------------------------------------------------------------------+
 * | Zox Module: Games Net                                            |
 * |                                                                  |
 * |  Hosting a game - Its realm sent to peers - A joined game        |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  A game in a room, on networking's rooms:
 *
 *      - a hosting player's room opens once its game plays (NetHosting), named as its realm, in its realm
 *      - each peer joining is sent the realm's seed (zox_packet_realm, reliable)
 *      - a client's game loads that realm, not saved (it has no folder)
 *      - the game's end leaves the room (a host closes it)
 *
 *  Off with zox_disable_net.
 */
zox_tag(NetRealmSent);      // a peer the host sent its realm to
byte zox_packet_realm = 0;  // reliable [type][seq][realm seed 8]

// the realm a player's game is in, 0 if none
static inline entity net_player_realm(ecs* world, entity player) {
    const entity game = zox_valid(player) ? zox_get_link(world, player, GameLink) : 0;
    return zox_valid(game) ? zox_get_link(world, game, RealmLink) : 0;
}

// each peer joining a hosted game is sent its realm (a peer spawned this frame is there next)
void net_realm_send_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SocketLink);
    zox_sys_out(ReliableQueue);
    zox_sys_out(NetSequence);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SocketLink, socket);
        zox_sys_o(ReliableQueue, reliables);
        zox_sys_o(NetSequence, sequence);
        const entity realm = net_player_realm(world, zox_get_link(world, e, NetLink));
        if (socket->value < 0 || !zox_valid(realm)) {
            continue;
        }
        entity peers[zox_net_peers_max];
        const uint count = net_peers(world, e, peers, zox_net_peers_max);
        for (uint j = 0; j < count; j++) {
            if (zox_has(peers[j], NetRealmSent)) {
                continue;
            }
            PacketWriter w = packet_writer_reliable(zox_packet_realm);
            packet_write_lint(&w, zox_getv(realm, Seed));
            net_send_reliable(socket->value, reliables, sequence, zox_getv(peers[j], TargetNetAddress),
                zox_getv(peers[j], TargetNetPort), &w);
            zox_add(peers[j], NetRealmSent);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_realm_send_system);

// a client's game loads the realm its room sent, a player's net player (not a test's)
void net_join_game_event(ecs* world, entity net_player) {
    const entity player = zox_valid(net_player) ? zox_get_link(world, net_player, NetLink) : 0;
    const entity game = zox_valid(player) ? zox_get_link(world, player, GameLink) : 0;
    if (!zox_valid(game) || zox_getv(game, GameState) != zox_game_none) {
        return;
    }
    // the realm can come with the welcome, in one frame: it waits for it
    if (!zox_has(net_player, NetJoined)) {
        delay_event(world, &net_join_game_event, net_player, 0.05);
        return;
    }
    const entity realm = spawn_realm(world, game, zox_getv(net_player, Seed));
    zox_set_parent(world, net_player, realm);   // its peers, and what stands for them, go with the realm
    zox_setv(game, GameStateTarget, zox_game_load_start);
}

// a client hears its room's realm: its game loads it (outside the systems, it spawns a realm)
//  - from its host whether welcomed yet or not: the welcome's NetJoined isn't there till the frame's merge, and both
//      can be read in one frame (its ack sent, never again)
//  - main thread: it spawns the delayed event
void net_realm_receive_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PacketQueue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PacketQueue, queue);
        const entity host = net_host_connection(world, e);
        if (!zox_valid(host)) {
            continue;
        }
        for (size_t j = 0; j < queue->count; j++) {
            const PacketUpdate* update = &queue->ptr[j];
            if (update->state != zox_packet_queue_process || update->type != zox_packet_realm ||
                !net_endpoint_is(world, host, update->ip, (int) update->port))
            {
                continue;
            }
            PacketReader r = packet_reader(update->data, update->size);
            packet_read_byte(&r);
            packet_read_ushort(&r);
            const lint seed = packet_read_lint(&r);
            if (!r.ok || zox_has(e, Seed)) {
                continue;   // broken, or had already
            }
            zox_setv(e, Seed, seed);
            zox_logv("[net] the room's realm seed [%lld]", (long long) seed);
            if (zox_valid(zox_get_link(world, e, NetLink))) {
                delay_event(world, &net_join_game_event, e, 0);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(net_realm_receive_system);

// the game's state changed (its core Dirty): a hosting player's room opens once it plays, every room closes at the end
void game_state_net_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        const byte playing = state->value == zox_game_state_playing;
        const byte ended = state->value == zox_game_state_the_end;
        if (!playing && !ended) {
            continue;
        }
        // its players are its children
        entity players[16];
        uint count = 0;
        iter it2 = zox_children(world, e);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                const entity child = it2.entities[j];
                if (count < 16 && (zox_has(child, NetHosting) || zox_valid(zox_get_link(world, child, NetLink)))) {
                    players[count++] = child;
                }
            }
        }
        for (uint j = 0; j < count; j++) {
            const entity player = players[j];
            if (playing && zox_has(player, NetHosting) && !zox_valid(zox_get_link(world, player, NetLink))) {
                const entity realm = zox_get_link(world, e, RealmLink);
                if (!zox_valid(realm)) {
                    continue;
                }
                // named as its realm (realm.txt), else from its seed
                RealmInfo info = { 0 };
                const FolderPath* path = zox_get(realm, FolderPath);
                if (!path->value[0] || !load_realm_info(path->value, &info) || !info.name[0]) {
                    realm_default_name((uint) zox_getv(realm, Seed), info.name, sizeof(info.name));
                }
                const entity room = net_host(world, player, info.name);
                if (room) {
                    zox_set_parent(world, room, realm);     // its peers, and what stands for them, go with the realm
                }
            } else if (ended) {
                net_leave(world, player);
            }
        }
    }
}

void import_gamesnet(ecs* world) {
    zox_module(gamesnet);
    zoxd_tag(NetRealmSent);
    zox_packet_realm = zox_net_register_packet("realm", 1);
    zox_system(
        net_realm_send_system,
        zoxp_update,
        [in] networking.SocketLink,
        [out] networking.ReliableQueue,
        [out] networking.NetSequence,
        [none] networking.NetRoom
    );
    zox_system_1(
        net_realm_receive_system,
        zoxp_spawn,
        [in] networking.PacketQueue,
        [none] networking.NetPlayer
    );
    zox_on_add(game_state_net_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
