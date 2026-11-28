// tst: network_host_game, a hosting player's room opens as its game plays, a client's body walks in it, its pause
//  menu says so
//  - in a game, the player hosting (NetHosting, as Host's New Realm adds): its room opens on a host port, in its realm,
//    named as it (games/net)
//  - a test net player finds it (discover), joins it, is sent the realm's seed, sends a transform beside the host's
//    character: the room spawns a body for it (a NetBody character in the realm, net_body_spawn_system) that moves there
//  - paused: the pause menu's label says [Hosting ...] with two players
//  - run: bash bsh/tst.sh network_host_game
static byte zox_tst_netui_host_stage = 0;
static entity zox_tst_netui_host_room = 0;
static entity zox_tst_netui_host_client = 0;
static entity zox_tst_netui_host_label = 0;
static float3 zox_tst_netui_host_at;

// the pause menu's room label, 0 if none
static entity zox_tst_netui_room_label(ecs* world, entity e) {
    if (zox_has(e, NetRoomLabel)) {
        return e;
    }
    entity found = 0;
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (!found) {
                found = zox_tst_netui_room_label(world, it.entities[i]);
            }
        }
    }
    return found;
}

byte zox_tst_network_host_game_ready(ecs* world) {
    const entity player = dbg_player;
    if (!zox_valid(player)) {
        return 0;
    }
    if (zox_tst_netui_host_stage == 0) {
        zox_tst_network_begin();
        zox_add(player, NetHosting);
        zox_tst_netui_host_stage = 1;
        return 0;
    }
    const entity game = zox_get_link(world, player, GameLink);
    if (zox_tst_netui_host_stage == 1) {
        zox_tst_waiting = "the hosting player's room";
        zox_tst_progress(zox_tst_game_state(world, player));
        const entity link = zox_get_link(world, player, NetLink);
        if (!zox_valid(link) || !zox_has(link, NetRoom) || !zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_netui_host_room = link;
        zox_tst_netui_host_client = spawn_net_player(world, 0, (byte4) { 0, 0, 0, 0 }, 0);
        zox_tst_netui_host_stage = 2;
        return 0;
    }
    if (zox_tst_netui_host_stage == 2) {
        zox_tst_waiting = "the test client to find the room";
        const NetRoomsFound* found = zox_get(zox_tst_netui_host_client, NetRoomsFound);
        const uint id = zox_getv(zox_tst_netui_host_room, NetRoomId);
        for (int i = 0; i < found->length; i++) {
            if (found->value[i].id == id) {
                // as net_join_room does, for a client without a player of its own
                const entity host = net_host_connection(world, zox_tst_netui_host_client);
                zox_setv(host, TargetNetAddress, found->value[i].ip);
                zox_setv(host, TargetNetPort, found->value[i].port);
                zox_setv(host, NetLastSeen, zox_net_clock());
                net_send_join(world, zox_tst_netui_host_client, found->value[i].ip, found->value[i].port, 2024);
                zox_tst_netui_host_stage = 3;
            }
        }
        return 0;
    }
    if (zox_tst_netui_host_stage == 3) {
        zox_tst_waiting = "the test client to be welcomed";
        if (!zox_has(zox_tst_netui_host_client, NetJoined)) {
            return 0;
        }
        const entity character = zox_get_link(world, player, CharacterLink);
        zox_tst_netui_host_at = float3_add(zox_getv(character, Position3D), (float3) { 1.5f, 0, 0 });
        zox_tst_netui_host_stage = 4;
    }
    if (zox_tst_netui_host_stage == 4) {
        // its transform, every frame (unreliable, as a client's would come)
        static uint tick = 0;
        PacketWriter w = net_transform_packet(zox_getv(zox_tst_netui_host_client, NetPeerId), ++tick,
            zox_tst_netui_host_at, float4_identity);
        const entity host = net_host_connection(world, zox_tst_netui_host_client);
        net_send_packet(zox_tst_network_socket(world, zox_tst_netui_host_client), zox_getv(host, TargetNetAddress),
            zox_getv(host, TargetNetPort), &w);
        zox_tst_waiting = "the client's body beside the host";
        entity peers[4];
        const uint count = net_peers(world, zox_tst_netui_host_room, peers, 4);
        const entity body = count ? zox_get_link(world, peers[0], NetBodyLink) : 0;
        if (!zox_valid(body) || float3_distance(zox_getv(body, Position3D), zox_tst_netui_host_at) > 0.5f) {
            return 0;
        }
        zox_setv(game, GameStateTarget, zox_game_state_paused);
        zox_tst_netui_host_stage = 5;
        return 0;
    }
    zox_tst_waiting = "the pause menu's room label";
    zox_tst_netui_host_label = zox_valid(shared_canvas) ? zox_tst_netui_room_label(world, shared_canvas) : 0;
    return zox_tst_netui_host_label != 0;
}

void zox_tst_network_host_game_check(ecs* world) {
    const entity player = dbg_player;
    const entity game = zox_get_link(world, player, GameLink);
    const entity realm = zox_get_link(world, game, RealmLink);
    const entity room = zox_tst_netui_host_room;
    // its realm's seed sent to the client joining (games/net, reliable)
    const entity client = zox_tst_netui_host_client;
    zox_tst_check(zox_has(client, Seed) && zox_getv(client, Seed) == zox_getv(realm, Seed),
        "the client was sent realm seed [%lld], the realm's [%lld]",
        zox_has(client, Seed) ? (long long) zox_getv(client, Seed) : 0ll, (long long) zox_getv(realm, Seed));
    zox_tst_check(zox_get_parent(world, room) == realm, "the room isn't in its realm");
    const int port = zox_getv(room, NetPort);
    zox_tst_check(port >= zox_net_host_port && port < zox_net_host_port + zox_net_host_ports, "the room is on port [%i]", port);
    zox_tst_check(zox_get(room, ZoxName)->value[0], "the room has no name");
    entity peers[4];
    const uint count = net_peers(world, room, peers, 4);
    const entity body = count ? zox_get_link(world, peers[0], NetBodyLink) : 0;
    zox_tst_check(zox_valid(body) && zox_has(body, NetBody) && zox_get_link(world, body, RealmLink) == realm,
        "the client's body isn't a NetBody character in the realm");
    zox_tst_check(zox_tst_netui_text_starts(world, zox_tst_netui_host_label, "Hosting "), "the pause label doesn't say Hosting");
    char expected[96];
    snprintf(expected, sizeof(expected), "Hosting %s :%i [2]", zox_get(room, ZoxName)->value, port);
    zox_tst_check(zox_tst_netui_text_is(world, zox_tst_netui_host_label, expected), "the pause label isn't [%s]", expected);
}
