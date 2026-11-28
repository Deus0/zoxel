// tst: network_join_game, a room's row clicked: welcomed, the player's game loads the room's realm and streams to it
//  - a room hosting on a host port, its host's realm seed 4321 (no game of its own: test entities); Multiplayer
//    clicked, its row clicked (a reliable join)
//  - welcomed: the multiplayer menu closes, the realm's seed comes (games/net), a realm with it loads (no folder: not
//    saved), the player's character spawns from the seed it joined with
//  - the room has its peer, and the peer's streamed position follows the character (its transforms, unreliable)
//  - run: bash bsh/tst.sh network_join_game
static byte zox_tst_netui_join_stage = 0;
static entity zox_tst_netui_join_room = 0;

byte zox_tst_network_join_game_ready(ecs* world) {
    const entity player = dbg_player;
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    if (zox_tst_netui_join_stage == 0) {
        zox_tst_waiting = "the main menu";
        const entity main_menu = zox_tst_main_menu(world, player, canvas);
        if (!main_menu) {
            return 0;
        }
        zox_tst_netui_join_room = zox_tst_netui_spawn_room(world, "Tst Join", 778, 4321);
        if (!zox_tst_netui_join_room || !zox_tst_menus_click(world, player, main_menu, button_event_menu_multiplayer,
            "Multiplayer"))
        {
            return 1;
        }
        zox_tst_netui_join_stage = 1;
        return 0;
    }
    if (zox_tst_netui_join_stage == 1) {
        zox_tst_waiting = "the multiplayer menu to list [Tst Join [1]]";
        const entity window = zox_tst_menu(world, canvas, zox_id(MenuMultiplayer));
        const entity text = window ? zox_tst_netui_row_text_in(world, window, 0) : 0;
        if (!zox_tst_netui_text_is(world, text, "Tst Join [1]")) {
            return 0;
        }
        zox_tst_click(world, player, zox_get_parent(world, text));
        zox_tst_netui_join_stage = 2;
        return 0;
    }
    if (zox_tst_netui_join_stage == 2) {
        zox_tst_waiting = "the joined player's character";
        zox_tst_progress(zox_tst_game_state(world, player));
        if (!zox_valid(zox_get_link(world, player, CharacterLink))) {
            return 0;
        }
        zox_tst_netui_join_stage = 3;
    }
    // its transforms reach the room
    zox_tst_waiting = "the room's peer to follow the character";
    entity peers[4];
    const uint count = net_peers(world, zox_tst_netui_join_room, peers, 4);
    const entity character = zox_get_link(world, player, CharacterLink);
    return count && zox_getv(peers[0], NetTick) > 0 &&
        float3_distance(zox_getv(peers[0], NetPosition), zox_getv(character, Position3D)) < 1;
}

void zox_tst_network_join_game_check(ecs* world) {
    const entity player = dbg_player;
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity game = zox_get_link(world, player, GameLink);
    const entity realm = zox_get_link(world, game, RealmLink);
    zox_tst_check(!zox_tst_menu(world, canvas, zox_id(MenuMultiplayer)), "the multiplayer menu stayed open");
    zox_tst_check(zox_valid(realm) && zox_getv(realm, Seed) == 4321, "the realm's seed is [%lld], expected the room's [4321]",
        zox_valid(realm) ? (long long) zox_getv(realm, Seed) : 0ll);
    zox_tst_check(zox_valid(realm) && !zox_get(realm, FolderPath)->value[0], "the joined realm has a save folder [%s]",
        zox_valid(realm) ? zox_get(realm, FolderPath)->value : "");
    const entity character = zox_get_link(world, player, CharacterLink);
    entity peers[4];
    const uint count = net_peers(world, zox_tst_netui_join_room, peers, 4);
    zox_tst_check(count == 1, "the room has [%u] peers, expected the player", count);
    if (count && zox_has(player, Seed)) {
        zox_tst_check(zox_getv(peers[0], Seed) == zox_getv(player, Seed), "the room's peer has seed [%lld], the player [%lld]",
            (long long) zox_getv(peers[0], Seed), (long long) zox_getv(player, Seed));
        zox_tst_check(zox_getv(character, Seed) == zox_getv(player, Seed), "the character's seed [%lld] isn't the joined one [%lld]",
            (long long) zox_getv(character, Seed), (long long) zox_getv(player, Seed));
    }
    zox_tst_check(zox_has(player, Seed), "the joined player has no seed of its own");
    // the host kept: a room without a character still pings (zox_packet_ping), the client heard it lately
    const entity net_player = zox_get_link(world, player, NetLink);
    const entity host = zox_valid(net_player) ? net_host_connection(world, net_player) : 0;
    zox_tst_check(zox_valid(host) && zox_has(host, NetLastSeen) && zox_net_clock() - zox_getv(host, NetLastSeen) < 2,
        "the client hasn't heard its host lately");
}
