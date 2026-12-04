// tst: network_pair, two games on one machine: one hosts, the other joins, each sees the other's body move
//  - run with its client beside it (bsh/tst.sh paired_tests, a second process), on a net port of their own
//  - network_pair, the host: in a game, hosting (NetHosting); its client's peer joins, its body spawns, the client
//    moves and the body follows it there; the client's block comes into its terrain, it places one back; it passes
//    once the client has left (its leave packet)
//  - network_pair_client, the client: from the menus, Multiplayer, the host's room's row joined; its game loads the
//    room's realm, its character spawns, the host's body is where the host streams it; it moves 3 metres, streams
//    a while, places a block (the host's terrain gets it), sees the host's block in its own, passes, and leaves
//  - a block is placed only once its chunk and VoxelNodeQueue are there; a slow client's missing chunk used to skip
//    the edit and advance, leaving both processes waiting for blocks that were never queued
//  - run: bash bsh/tst.sh network_pair
static byte zox_tst_net_pair_stage = 0;
static float3 zox_tst_net_pair_first;       // where the client's peer first was (host)
static float zox_tst_net_pair_moved = 0;    // how far it streamed from there (host)
static float zox_tst_net_pair_gap = 0;      // its body from its streamed position, once moved (host)
static uint zox_tst_net_pair_sent_at = 0;   // the client's transforms sent when it moved (client)

static byte zox_tst_net_pair_placed = 0;      // the host placed its block (host)
static int3 zox_tst_net_pair_host_block;        // where (host)

// a player's terrain, its game's realm's
static entity zox_tst_net_pair_terrain(ecs* world, entity player) {
    const entity realm = zox_get_link(world, zox_get_link(world, player, GameLink), RealmLink);
    return zox_valid(realm) ? zox_get_link(world, realm, TerrainLink) : 0;
}

// places a block as a player does (shared with its room): the realm's first, 4 blocks over a character
static byte zox_tst_net_pair_place(ecs* world, entity player, int3 offset, int3* placed) {
    const entity terrain = zox_tst_net_pair_terrain(world, player);
    const entity character = zox_get_link(world, player, CharacterLink);
    if (!zox_valid(terrain) || !zox_valid(character)) {
        return 0;
    }
    const int3 block = int3_add(real_position_to_block_position(zox_getv(character, Position3D),
        zox_getv(terrain, BlockScale)), offset);
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNodeQueue)) {
        return 0;
    }
    zox_muter(chunk, VoxelNodeQueue, queue);
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .position = local, .value = 1, .origin = zox_voxel_origin_player });
    *placed = block;
    return 1;
}

// the host's room's first peer, 0 till one joins
static entity zox_tst_net_pair_peer(ecs* world, entity player) {
    const entity room = zox_get_link(world, player, NetLink);
    entity peers[4];
    const uint count = zox_valid(room) && zox_has(room, NetRoom) ? net_peers(world, room, peers, 4) : 0;
    return count ? peers[0] : 0;
}

byte zox_tst_network_pair_ready(ecs* world) {
    const entity player = dbg_player;
    if (!zox_valid(player)) {
        return 0;
    }
    if (zox_tst_net_pair_stage == 0) {
        zox_add(player, NetHosting);
        zox_tst_net_pair_stage = 1;
        return 0;
    }
    const entity room = zox_get_link(world, player, NetLink);
    if (zox_tst_net_pair_stage == 1) {
        zox_tst_waiting = "the host's room and character";
        zox_tst_progress(zox_tst_game_state(world, player));
        if (!zox_valid(room) || !zox_has(room, NetRoom) || !zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_net_pair_stage = 2;
    }
    const entity peer = zox_tst_net_pair_peer(world, player);
    if (zox_tst_net_pair_stage == 2) {
        zox_tst_waiting = "the client to join and stream (its peer, its body)";
        // while it loads its game it pings each second: progress
        zox_tst_progress(peer ? zox_getv(peer, NetLastSeen) : 0);
        const entity body = peer ? zox_get_link(world, peer, NetBodyLink) : 0;
        if (!zox_valid(body) || !zox_getv(peer, NetTick)) {
            return 0;
        }
        zox_tst_net_pair_first = zox_getv(peer, NetPosition);
        zox_tst_net_pair_stage = 3;
        return 0;
    }
    if (zox_tst_net_pair_stage == 3) {
        zox_tst_waiting = "the client to move, its body following";
        const entity body = peer ? zox_get_link(world, peer, NetBodyLink) : 0;
        if (!zox_valid(body)) {
            return 0;
        }
        const float3 at = zox_getv(peer, NetPosition);
        zox_tst_net_pair_moved = float3_distance(at, zox_tst_net_pair_first);
        zox_tst_net_pair_gap = float3_distance(zox_getv(body, Position3D), at);
        zox_tst_progress(zox_tst_net_pair_moved);
        if (zox_tst_net_pair_moved < 2 || zox_tst_net_pair_gap > 1) {
            return 0;
        }
        zox_tst_net_pair_stage = 4;
    }
    if (zox_tst_net_pair_stage == 4) {
        // the client's block: in the room's log, and in the host's terrain
        zox_tst_waiting = "the client's placed block in the host's terrain";
        const NetVoxelLog* log = zox_get(room, NetVoxelLog);
        if (!log->length || terrain_voxel_at(world, zox_tst_net_pair_terrain(world, player), log->value[0].block) != 1) {
            return 0;
        }
        if (!zox_tst_net_pair_place(world, player, (int3) { 0, 4, 0 }, &zox_tst_net_pair_host_block)) {
            zox_tst_waiting = "the host's block's chunk to load";
            return 0;
        }
        zox_tst_net_pair_placed = 1;
        zox_tst_net_pair_stage = 5;
    }
    zox_tst_waiting = "the client to leave";
    return !peer;
}

void zox_tst_network_pair_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_net_pair_moved >= 2, "the client's peer streamed [%f] metres, expected its 3", zox_tst_net_pair_moved);
    zox_tst_check(zox_tst_net_pair_gap <= 1, "its body was [%f] from where it streamed", zox_tst_net_pair_gap);
    zox_tst_check(zox_tst_net_pair_placed, "the client's block never reached the host");
}

byte zox_tst_network_pair_client_ready(ecs* world) {
    const entity player = dbg_player;
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    if (zox_tst_net_pair_stage == 0) {
        zox_tst_waiting = "the main menu";
        const entity main_menu = zox_tst_main_menu(world, player, canvas);
        if (!main_menu) {
            return 0;
        }
        if (!zox_tst_menus_click(world, player, main_menu, button_event_menu_multiplayer, "Multiplayer")) {
            return 1;
        }
        zox_tst_net_pair_stage = 1;
        return 0;
    }
    if (zox_tst_net_pair_stage == 1) {
        // the host starts its game as this boots: its room opens seconds later
        zox_tst_waiting = "the host's room in the multiplayer menu";
        const entity window = zox_tst_menu(world, canvas, zox_id(MenuMultiplayer));
        const entity net_player = zox_get_link(world, player, NetLink);
        const entity text = window ? zox_tst_netui_row_text_in(world, window, 0) : 0;
        if (!zox_valid(net_player) || !zox_get(net_player, NetRoomsFound)->length || !zox_valid(text)) {
            return 0;
        }
        zox_tst_click(world, player, zox_get_parent(world, text));
        zox_tst_net_pair_stage = 2;
        return 0;
    }
    const entity net_player = zox_get_link(world, player, NetLink);
    const entity character = zox_get_link(world, player, CharacterLink);
    if (zox_tst_net_pair_stage == 2) {
        zox_tst_waiting = "the joined game's character";
        zox_tst_progress(zox_tst_game_state(world, player));
        if (!zox_valid(character) || !zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_net_pair_stage = 3;
    }
    if (zox_tst_net_pair_stage == 3) {
        zox_tst_waiting = "the host's body where it streams";
        entity peers[4];
        const uint count = zox_valid(net_player) ? net_peers(world, net_player, peers, 4) : 0;
        const entity host = net_peer_by_id(world, peers, count, zox_net_host_peer);
        const entity body = host ? zox_get_link(world, host, NetBodyLink) : 0;
        if (!zox_valid(body) || !zox_getv(host, NetTick) ||
            float3_distance(zox_getv(body, Position3D), zox_getv(host, NetPosition)) > 1)
        {
            return 0;
        }
        // moves, the host watches its body follow
        zox_setv(character, Position3D, float3_add(zox_getv(character, Position3D), (float3) { 3, 0, 0 }));
        zox_tst_net_pair_sent_at = zox_getv(net_player, NetTick);
        zox_tst_net_pair_stage = 4;
        return 0;
    }
    if (zox_tst_net_pair_stage == 4) {
        // two seconds of transforms after it moved (20), then it places a block
        zox_tst_waiting = "its transforms streamed after moving";
        if (zox_getv(net_player, NetTick) < zox_tst_net_pair_sent_at + 2 * zox_net_transform_rate) {
            return 0;
        }
        if (!zox_tst_net_pair_place(world, player, (int3) { 0, 4, 0 }, &zox_tst_net_pair_host_block)) {
            zox_tst_waiting = "the client's block's chunk to load";
            return 0;
        }
        zox_tst_net_pair_stage = 5;
        return 0;
    }
    // the host places one once it has the client's: another block in the log, in the client's terrain
    zox_tst_waiting = "the host's placed block in the client's terrain";
    const NetVoxelLog* log = zox_get(net_player, NetVoxelLog);
    for (int i = 0; i < log->length; i++) {
        if (!int3_equals(log->value[i].block, zox_tst_net_pair_host_block) &&
            terrain_voxel_at(world, zox_tst_net_pair_terrain(world, player), log->value[i].block) == 1)
        {
            return 1;
        }
    }
    return 0;
}

void zox_tst_network_pair_client_check(ecs* world) {
    const entity player = dbg_player;
    const entity net_player = zox_get_link(world, player, NetLink);
    zox_tst_check(zox_valid(net_player) && zox_has(net_player, NetJoined), "the client isn't in the room");
    const entity game = zox_get_link(world, player, GameLink);
    const entity realm = zox_get_link(world, game, RealmLink);
    zox_tst_check(zox_valid(realm) && zox_has(net_player, Seed) && zox_getv(realm, Seed) == zox_getv(net_player, Seed),
        "the client's realm isn't the room's");
    // it says it's leaving, so the host passes without waiting for it to time out
    net_leave(world, player);
}
