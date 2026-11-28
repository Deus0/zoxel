// why the players character has not spawned yet, for tests/debugging
const char* zox_player_spawn_blocked = "";

byte find_position_in_terrain(
    ecs* world,
    entity terrain,
    int3 block_position,
    TerrainPlace* output)
{
    float block_scale = zox_getv(terrain, BlockScale);
    byte terrain_depth = zox_getv(terrain, NodeDepth);
    int3 chunk_position = block_position_to_chunk_position(block_position, terrain_depth);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    entity chunk;
    const VoxelNode *voxel_node_above = NULL;
    byte node_depth = 0;
    byte found_position = 0;
    byte3 in_chunk_position = byte3_zero;
    // its own column first (a home's door), then anywhere in its chunk
    const byte length = octree_size(terrain_depth);
    const byte2 column = (byte2) { ((block_position.x % length) + length) % length, ((block_position.z % length) + length) % length };
    for (byte pass = 0; pass < 2 && !found_position; pass++) {
        const byte exact = !pass;
        voxel_node_above = NULL;
        for (sbyte y = render_distance_y; y >= -render_distance_y; y--) {
            chunk_position.y = y;
            chunk = int3_hashmap_get(chunks->value, chunk_position);
            // NOTE: a missing chunk may still be streaming in, search lower ones
            //  - this retries every frame, so missing chunks only report every few seconds (it spammed 7 lines a frame)
            if (!zox_valid(chunk)) {
                static double last_missing_log = 0;
                if (zox_current_time - last_missing_log > 5.0) {
                    last_missing_log = zox_current_time;
                    zox_logw("Spawn finder: missing Chunk at [%ix%ix%i], Chunks [%i]",
                        chunk_position.x, chunk_position.y, chunk_position.z,
                        count_int3_hashmap(chunks->value));
                }
                continue;
            }
            // If generating, we wait until done
            if (zox_has(chunk, GenerateChunk)) {
                static char reason[96];
                snprintf(reason, sizeof(reason), "chunk [%ix%ix%i] generating [%i]", chunk_position.x, chunk_position.y, chunk_position.z, zox_getv(chunk, GenerateChunk));
                zox_player_spawn_blocked = reason;
                return 0;
            }
            // a chunk being deleted (streamed away) has lost its voxels: wait, like a missing one
            if (!zox_has(chunk, VoxelNode) || !zox_has(chunk, NodeDepth)) {
                zox_player_spawn_blocked = "a chunk in the column is being deleted";
                return 0;
            }
            const VoxelNode* chunkd = zox_get(chunk, VoxelNode);
            node_depth = zox_getv(chunk, NodeDepth);
            const byte ground = exact && node_depth == terrain_depth ?
                find_position_on_ground(chunkd, voxel_node_above, node_depth, column) : 255;
            if (ground != 255) {
                in_chunk_position = (byte3) { column.x, ground, column.y };
                found_position = 1;
                break;
            }
            if (!exact && find_random_position_on_ground(
                chunkd,
                voxel_node_above,
                node_depth,
                200,
                &in_chunk_position))
            {
                found_position = 1;
                break;
            }
            voxel_node_above = chunkd;
        }
    }
    if (!found_position) {
        zox_player_spawn_blocked = "no ground found in column";
        static double last_failed_log = 0;
        if (zox_current_time - last_failed_log > 5.0) {
            last_failed_log = zox_current_time;
            int count = count_int3_hashmap(chunks->value);
            zox_loge("Failed finding spawn position for player in column [%ix%i]; Chunks [%i]",
                chunk_position.x, chunk_position.z, count);
        }
        return 0;
    }
    float3 positionf = byte3_to_float3(in_chunk_position);
    float3_scale_p(&positionf, block_scale);
    if (zox_valid(chunk)) {
        float3 chunk_positionf = zox_getv(chunk, Position3D);
        float3_add_float3_p(&positionf, chunk_positionf); // chunk
    }
    float3_add_float3_p(&positionf, float3_single(block_scale * 0.5f));
    float4 rotation = quaternion_from_euler(
        (float3) {
            0,
            (zox_rand() % 361) * degreesToRadians,
            0 });
    output->chunk = chunk;
    output->chunk_position = chunk_position;
    output->position = positionf;
    output->rotation = rotation;
    return 1;
}

// NOTE: Here we spawn our new player character
entity game_start_player_new(
    ecs *world,
    entity player,
    entity realm,
    entity terrain,
    entity camera,
    float3* spawned_position,
    byte at_home,
    byte dbg_log)
{
    lint realm_seed = zox_getv(realm, Seed);
    float terrain_scale = zox_getv(terrain, BlockScale);
    float3 camera_position = zox_getv(camera, Position3D);
    int3 camera_block_position = real_position_to_block_position(camera_position, terrain_scale);
    // a player in a room has its own seed (networking/peers), others' bodies are made from it too
    lint character_seed = zox_has(player, Seed) ? zox_getv(player, Seed) : seed_rand(realm_seed);
    TerrainPlace placer;
    // a respawn at its bed (HomePosition, a respawn point) if its chunk is there, else the ground near the camera
    const byte has_home = at_home && zox_has(player, HomePosition);
    const float3 home = has_home ? zox_getv(player, HomePosition) : float3_zero;
    if (has_home && terrain_voxel_at(world, terrain, real_position_to_block_position(home, terrain_scale)) >= 0) {
        placer.position = home;
    } else if (!find_position_in_terrain(world, terrain, camera_block_position, &placer)) {
        return 0;
    }
    // named from its seed (a loaded character keeps its seed, so its name)
    char name[64];
    generate_name(character_seed, name);
    *spawned_position = placer.position;
    entity e = spawn_character3_player(
        world,
        prefab_character3_player,
        player,
        realm,
        terrain,
        character_seed,
        placer.position,
        quaternion_identity,
        name);
    return e;
}

entity game_start_player_load(
    ecs *world,
    entity player,
    entity realm,
    entity terrain,
    float3* spawned_position,
    byte dbg_log)
{
    // TODO: Load Character Seed
    lint realm_seed = zox_getv(realm, Seed);
    lint character_seed = seed_rand(realm_seed); // , 0, 100000);
    float terrain_scale = zox_getv(terrain, BlockScale);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    TerrainPlace placer;
    placer.chunk = 0;
    // load position for spawning
    load_character_player(world, realm, player, &placer.position, &placer.euler, &placer.rotation);
    byte depth = terrain_depth;
    int3 chunk_position = real_position_to_chunk_position(placer.position, powers_of_two[depth], terrain_scale);
    if (chunk_position.y < -render_distance_y) {
        zox_log("Load Position Y out of Bounds [%i] of [%i]", chunk_position.y, render_distance_y);
        chunk_position.y = render_distance_y - 1;
    }
    if (chunk_position.y > render_distance_y) {
        zox_log("Load Position Y out of Bounds [%i] of [%i]", chunk_position.y, render_distance_y);
        chunk_position.y = render_distance_y - 1;
    }
    placer.chunk = int3_hashmap_get(chunks->value, chunk_position);
    // Still loading
    if (!zox_valid(placer.chunk)) {
        zox_player_spawn_blocked = "load: save position chunk missing";
        if (dbg_log) {
            zox_log("   - Chunk Invalid at [%ix%ix%i]", chunk_position.x, chunk_position.y, chunk_position.z);
        }
        return 0;
    }
    if (zox_has(placer.chunk, GenerateChunk)) {
        zox_player_spawn_blocked = "load: save position chunk generating";
        if (dbg_log) {
            zox_log("   - Chunk is Generating at [%ix%ix%i]", chunk_position.x, chunk_position.y, chunk_position.z);
        }
        return 0;
    }
    char name[64];
    generate_name(character_seed, name);
    *spawned_position = placer.position;
    entity e = spawn_character3_player(
        world,
        prefab_character3_player,
        player,
        realm,
        terrain, character_seed,
        placer.position,
        quaternion_identity,
        name);
    return e;
}

// NOTE: Player Spawns Player Character
// TODO: Remove terrain load checks out this, and just change player from game when terrain is loaded
void player_begin_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(PlayerState);
    zox_sys_out(PlayerStateDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(PlayerState, state);
        zox_sys_o(PlayerStateDirty, dirty);
        // Now Spawning Character
        if (state->value != zox_player_state_starting) {
            continue;
        }
        entity game = zox_get_parent(world, e);
        entity realm = zox_get_link(world, game, RealmLink);
#ifdef zox_safety_checks
        if (!zox_valid(realm)) {
            zox_loge("Player has Invalid Realm");
            continue;
        }
#endif
        entity terrain = zox_get_child_by_id(
            world,
            realm,
            zox_id(Terrain));
#ifdef zox_safety_checks
        if (!zox_valid(terrain)) {
            zox_loge("Player has Invalid Terrain");
            continue;
        }
#endif
        // Wait for Terrain to load
        if (zox_has(terrain, Loading)) {
            zox_player_spawn_blocked = "terrain Loading";
            if (dbg_log) {
                zox_log("Terrain is still Loading [%s]",
                    zox_getn(terrain));
            }
            continue;   // checked each frame while starting, no dirty: that re-ran every player state observer
        }
        entity old_character = zox_get_link(world, e, CharacterLink);
        if (zox_valid(old_character)) {
            zox_loge("Trying to load character twice [zox_player_state_starting]");
            state->value = zox_player_state_play_trigger; // zox_player_state_play_begin;
            dirty->value = zox_dirty_trigger;
            zox_add(e, Dirty);
            continue;
        }
        // actually we need to do this on loaded player model for bounds
        // if character
        const FolderPath* path = zox_get(realm, FolderPath);
        char name[32];
        byte is_new_game = !has_save_game_file(path->value, get_player_save_file(e, name, sizeof(name)));
        entity character;
        float3 spawn_position;
        // a new game's player has no bed yet (its last game's was in another world)
        if (zox_has(e, HomePosition)) {
            zox_remove(e, HomePosition);
        }
        if (!is_new_game) {
            character = game_start_player_load(
                world,
                e,
                realm,
                terrain,
                &spawn_position,
                dbg_log);
            if (!character) {
                if (dbg_log) {
                    zox_log("[%s] Terrain Position not ready for load game", zox_getn(e));
                }
                continue;
            }
        } else {
            entity camera = zox_get_link(world, e, CameraLink);
            character = game_start_player_new(
                world,
                e,
                realm,
                terrain,
                camera,
                &spawn_position,
                0,
                dbg_log);
            if (!character) {
                if (dbg_log) {
                    zox_log("[%s] Terrain Position not found for new game", zox_getn(e));
                }
                continue;
            }
        }
        zox_link(world, e, CharacterLink, character);
        if (dbg_log) {
            zox_log("[%s] Player Character Spawned at [%fx%fx%f]",
                is_new_game ? "New" : "Load",
                spawn_position.x,
                spawn_position.y,
                spawn_position.z);
        }
        // NOTE: Removed spawn arrow from first spawn position
        /*spawn_arrow3D(
            world,
            spawn_position,
            (float3) { 0, 1, 0}, 0.2f, 6, 30);
        // particles up the arrow, as long as it lives: to see them on a new device at a glance (their size, their
        //  colour, see through), a colour each
        const color arrow_colors[4] = { { 255, 60, 60, 255 }, { 60, 255, 60, 255 }, { 60, 120, 255, 255 }, { 255, 255, 255, 255 } };
        for (byte j = 0; j < 4; j++) {
            const float3 at = float3_add(spawn_position, (float3) { 0, 0.25f + j * 0.25f, 0 });
            const entity emitter = spawn_particle3D_emitter_at(world, at, 30, (float3) { 0.15f, 0.05f, 0.15f }, arrow_colors[j]);
            zox_set(emitter, DestroyInTime, { 30 });
        }*/
        // Needs ui spawn after frame
        play_realm_music(world, realm);
        entity mouse = zox_get_child_by_id(world, e, zox_id(Mouse));
        if (mouse) {
            zox_setv(mouse, MouseLock, 1);
        }
        state->value = zox_player_state_play_trigger;
        dirty->value = zox_dirty_trigger;
        zox_add(e, Dirty);
    }
    zox_sys_on_end();
} zoxd_system(player_begin_system);
