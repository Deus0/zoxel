// tst: terrain_faces, no drawn face around the player is hidden by both adjacent voxels' materials
//  - a real game, settled terrain, all valid chunks four chunk cells around the player
//  - uses the same all-axis mesh adjacency check as chunk_mesh_faces; a game test, not a regular suite test
//  - run: bash bsh/game_tests/run.sh terrain_faces; on Android select it with zox_android_tests
#define zox_tst_tf_radius 4
int zox_tst_tf_settled = 0;
int zox_tst_tf_chunks = 0;
int zox_tst_tf_faces = 0;

byte zox_tst_terrain_faces_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        zox_tst_waiting = "the player and terrain to spawn";
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_valid(character) ? zox_get_link(world, character, TerrainLink) : 0;
    if (!zox_valid(terrain)) {
        return 0;
    }
    if (zox_tst_terrain_busy(world, terrain)) {
        zox_tst_tf_settled = 0;
        zox_tst_waiting = "the terrain around the player to settle";
        return 0;
    }
    if (++zox_tst_tf_settled < 3) {
        return 0;
    }
    const int3 center = real_position_to_chunk_position(zox_getv(character, Position3D),
        octree_size(zox_getv(terrain, NodeDepth)), zox_getv(terrain, BlockScale));
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    zox_tst_meshing_underside_internal = 0;
    for (int x = -zox_tst_tf_radius; x <= zox_tst_tf_radius; x++)
    for (int y = -zox_tst_tf_radius; y <= zox_tst_tf_radius; y++)
    for (int z = -zox_tst_tf_radius; z <= zox_tst_tf_radius; z++) {
        const entity chunk = int3_hashmap_get(chunks->value, int3_add(center, (int3) { x, y, z }));
        if (!zox_valid(chunk)) {
            continue;
        }
        zox_tst_tf_chunks++;
        zox_tst_tf_faces += zox_tst_chunk_mesh_faces(world, terrain, chunk, zox_tst_meshing_underside_light, NULL);
    }
    return 1;
}

void zox_tst_terrain_faces_check(ecs* world) {
    (void) world;
    zox_log("[tst] terrain_faces: [%i] chunks, [%i] faces, [%i] internal", zox_tst_tf_chunks, zox_tst_tf_faces,
        zox_tst_meshing_underside_internal);
    zox_tst_check(zox_tst_tf_chunks > 0 && zox_tst_tf_faces > 0, "no terrain faces around the player were checked");
    zox_tst_check(!zox_tst_meshing_underside_internal, "[%i] faces around the player are hidden by both adjacent voxels' materials",
        zox_tst_meshing_underside_internal);
}
