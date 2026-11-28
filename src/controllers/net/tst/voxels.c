// tst: network_voxels, block edits through a room: a host's reach its peers, a client's are applied by the host and
//  echoed, a peer joining later is sent them all
//  - in a game, the player hosting; a test client (a net player, no game of its own) joins
//  - the host's player places a block above its character (a player's edit, zox_voxel_origin_player): the client
//    hears it (its NetVoxelLog)
//  - the client sends an edit beside it: the host's terrain has it (from the room, zox_voxel_origin_net), and the
//    client hears it back (the host decides)
//  - a second client joins: it's sent both (the room's log)
//  - run: bash bsh/tst.sh network_voxels
static byte zox_tst_net_voxels_stage = 0;
static entity zox_tst_net_voxels_clients[2] = { 0, 0 };
static int3 zox_tst_net_voxels_host_block;
static int3 zox_tst_net_voxels_client_block;
static byte zox_tst_net_voxels_value = 0;

// whether a room or net player has kept an edit of this block (to this value)
static byte zox_tst_net_voxels_logged(ecs* world, entity e, int3 block, byte value) {
    const NetVoxelLog* log = zox_get(e, NetVoxelLog);
    for (int i = 0; i < log->length; i++) {
        if (int3_equals(log->value[i].block, block) && log->value[i].value == value) {
            return 1;
        }
    }
    return 0;
}

// a test client joins the host's room on its port
static void zox_tst_net_voxels_join(ecs* world, entity client, entity room) {
    const entity host = net_host_connection(world, client);
    zox_setv(host, TargetNetAddress, ((byte4) { 127, 0, 0, 1 }));
    zox_setv(host, TargetNetPort, zox_getv(room, NetPort));
    zox_setv(host, NetLastSeen, zox_net_clock());
    net_send_join(world, client, (byte4) { 127, 0, 0, 1 }, zox_getv(room, NetPort), 77);
}

byte zox_tst_network_voxels_ready(ecs* world) {
    const entity player = dbg_player;
    if (!zox_valid(player)) {
        return 0;
    }
    if (zox_tst_net_voxels_stage == 0) {
        zox_tst_network_begin();
        zox_add(player, NetHosting);
        zox_tst_net_voxels_stage = 1;
        return 0;
    }
    const entity room = zox_get_link(world, player, NetLink);
    const entity game = zox_get_link(world, player, GameLink);
    const entity realm = zox_get_link(world, game, RealmLink);
    const entity terrain = zox_valid(realm) ? zox_get_link(world, realm, TerrainLink) : 0;
    if (zox_tst_net_voxels_stage == 1) {
        zox_tst_waiting = "the host's room and character";
        zox_tst_progress(zox_tst_game_state(world, player));
        if (!zox_valid(room) || !zox_has(room, NetRoom) || !zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_net_voxels_clients[0] = spawn_net_player(world, 0, (byte4) { 0, 0, 0, 0 }, 0);
        zox_tst_net_voxels_stage = 2;
        return 0;
    }
    const entity client = zox_tst_net_voxels_clients[0];
    if (zox_tst_net_voxels_stage == 2) {
        zox_tst_waiting = "the test client's socket";
        if (zox_getv(client, SocketLink) < 0) {
            return 0;
        }
        zox_tst_net_voxels_join(world, client, room);
        zox_tst_net_voxels_stage = 3;
        return 0;
    }
    if (zox_tst_net_voxels_stage == 3) {
        zox_tst_waiting = "the test client welcomed";
        if (!zox_has(client, NetJoined)) {
            return 0;
        }
        // the host's player places a block in the air over its head, as a placed block is queued
        const entity character = zox_get_link(world, player, CharacterLink);
        const float scale = zox_getv(terrain, BlockScale);
        const int3 at = real_position_to_block_position(zox_getv(character, Position3D), scale);
        zox_tst_net_voxels_host_block = int3_add(at, (int3) { 0, 4, 0 });
        zox_tst_net_voxels_client_block = int3_add(at, (int3) { 1, 4, 0 });
        zox_tst_net_voxels_value = 1;   // the realm's first block
        byte3 local;
        const entity chunk = terrain_chunk_local(world, terrain, zox_tst_net_voxels_host_block, &local);
        if (!chunk) {
            return 1;
        }
        zox_muter(chunk, VoxelNodeQueue, queue);
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .position = local, .value = zox_tst_net_voxels_value,
            .origin = zox_voxel_origin_player });
        zox_tst_net_voxels_stage = 4;
        return 0;
    }
    if (zox_tst_net_voxels_stage == 4) {
        zox_tst_waiting = "the test client to hear the host's edit";
        if (!zox_tst_net_voxels_logged(world, client, zox_tst_net_voxels_host_block, zox_tst_net_voxels_value)) {
            return 0;
        }
        // its own edit, as a client sends one
        const NetVoxelEdit edit = { .block = zox_tst_net_voxels_client_block, .value = zox_tst_net_voxels_value };
        const entity host = net_host_connection(world, client);
        net_send_voxels(zox_getv(client, SocketLink), zox_getm(client, ReliableQueue), zox_getm(client, NetSequence),
            zox_getv(host, TargetNetAddress), zox_getv(host, TargetNetPort), &edit, 1);
        zox_tst_net_voxels_stage = 5;
        return 0;
    }
    if (zox_tst_net_voxels_stage == 5) {
        zox_tst_waiting = "the host to apply the client's edit and echo it";
        if (terrain_voxel_at(world, terrain, zox_tst_net_voxels_client_block) != zox_tst_net_voxels_value ||
            !zox_tst_net_voxels_logged(world, client, zox_tst_net_voxels_client_block, zox_tst_net_voxels_value))
        {
            return 0;
        }
        zox_tst_net_voxels_clients[1] = spawn_net_player(world, 0, (byte4) { 0, 0, 0, 0 }, 0);
        zox_tst_net_voxels_stage = 6;
        return 0;
    }
    const entity late = zox_tst_net_voxels_clients[1];
    if (zox_tst_net_voxels_stage == 6) {
        zox_tst_waiting = "the late client's socket";
        if (zox_getv(late, SocketLink) < 0) {
            return 0;
        }
        zox_tst_net_voxels_join(world, late, room);
        zox_tst_net_voxels_stage = 7;
        return 0;
    }
    zox_tst_waiting = "the late client to be sent the room's edits";
    return zox_tst_net_voxels_logged(world, late, zox_tst_net_voxels_host_block, zox_tst_net_voxels_value) &&
        zox_tst_net_voxels_logged(world, late, zox_tst_net_voxels_client_block, zox_tst_net_voxels_value);
}

void zox_tst_network_voxels_check(ecs* world) {
    const entity player = dbg_player;
    const entity room = zox_get_link(world, player, NetLink);
    const entity realm = zox_get_link(world, zox_get_link(world, player, GameLink), RealmLink);
    const entity terrain = zox_get_link(world, realm, TerrainLink);
    zox_tst_check(terrain_voxel_at(world, terrain, zox_tst_net_voxels_host_block) == zox_tst_net_voxels_value,
        "the host's own block isn't there");
    zox_tst_check(zox_tst_net_voxels_logged(world, room, zox_tst_net_voxels_host_block, zox_tst_net_voxels_value) &&
        zox_tst_net_voxels_logged(world, room, zox_tst_net_voxels_client_block, zox_tst_net_voxels_value),
        "the room didn't keep both edits");
    zox_tst_check(zox_get(room, NetVoxelLog)->length == 2, "the room kept [%i] edits, expected two (one a block)",
        zox_get(room, NetVoxelLog)->length);
}
