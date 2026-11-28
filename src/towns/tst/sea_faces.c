// game test: sea_faces (bsh/game_tests/run.sh sea_faces), the real sea drawn without faces inside it: no water face
//  with water on both its sides (between chunks or not), the play test's water sides (2026-11-28: all water, full
//  detail, vulkan gpu meshing); the exact cases are tst water_border's
//  - a realm and terrain of its own, no player (world_only.c), a camera streaming the land round the nearest open
//    water (sea.c zox_tst_sea_find), as sea_level
//  - the camera walks over the sea a chunk or more at a time (out and back, a jump), settling each step: chunks change
//    detail both ways as it moves
//  - at each step: each chunk within 2 of the camera, its shown water meshes' faces (light_helpers.c
//    zox_tst_chunk_mesh_faces, gpu or cpu): a face with water on both sides at full detail (terrain_voxel_at) is wrong
//  - logs the faces, the wrong ones, at a chunk's border or inside it, and the first few: where, which way, its
//    chunk's depth, its neighbour's
//  - run: bash bsh/game_tests/run.sh sea_faces (--vulkan for gpu meshing, as play)
double zox_tst_seaf_begin = 0, zox_tst_seaf_streamed = 0;
float3 zox_tst_seaf_spot;
entity zox_tst_seaf_camera = 0;
int zox_tst_seaf_settled = 0;
int zox_tst_seaf_step = 0;
// the camera's walk over the sea, in chunks: out and back, a jump (chunks change detail both ways as it moves)
static const int3 zox_tst_seaf_steps[] = { { 1, 0, 0 }, { 1, 0, 0 }, { 0, 0, 1 }, { -3, 0, 0 }, { 0, 0, -2 }, { 2, 0, 1 } };
#define zox_tst_seaf_steps_count ((int) (sizeof(zox_tst_seaf_steps) / sizeof(zox_tst_seaf_steps[0])))
int zox_tst_seaf_total_faces = 0, zox_tst_seaf_total_wrong = 0, zox_tst_seaf_total_border = 0;
int zox_tst_seaf_total_walls = 0, zox_tst_seaf_total_walls_border = 0;

typedef struct {
    byte materials[256];
    int faces;
    int wrong;
    int wrong_border;
    int logged;
    int walls;          // upright water faces with air the other side: a wall of water (a source beside air would flow)
    int walls_border;   // ... on a chunk's border: its neighbour has air where it has water (generated apart)
    int walls_logged;
} zox_tst_seaf_count;

static inline byte zox_tst_seaf_water(ecs* world, entity terrain, const byte* materials, int3 block) {
    const int v = terrain_voxel_at(world, terrain, block);
    return v > 0 && block_material_liquid(materials[v]);
}

static void zox_tst_seaf_face(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    if (!face->liquid) {
        return;
    }
    zox_tst_seaf_count* count = data;
    count->faces++;
    int3 a, b;
    const byte axis = zox_tst_mesh_face_cells(face, &a, &b);
    if (axis == 3) {
        return;
    }
    const byte water_a = zox_tst_seaf_water(world, terrain, count->materials, a);
    const byte water_b = zox_tst_seaf_water(world, terrain, count->materials, b);
    const int side_length = octree_size(zox_getv(terrain, NodeDepth));
    // upright, water one side and air the other: a wall of water
    if (axis != 1 && water_a != water_b && terrain_voxel_at(world, terrain, water_a ? b : a) == 0) {
        const int along = axis == 0 ? a.x : a.z;
        const byte border = along % side_length == 0;
        count->walls++;
        count->walls_border += border;
        if (count->walls_logged < 8) {
            count->walls_logged++;
            const int3 w = water_a ? a : b, air = water_a ? b : a;
            zox_log("[tst] sea_faces:   a wall of water at [%i %i %i], air at [%i %i %i] (axis %c, %s)", w.x, w.y, w.z,
                air.x, air.y, air.z, "xyz"[axis], border ? "a chunk border" : "inside");
        }
    }
    if (!water_a || !water_b) {
        return;
    }
    count->wrong++;
    // on its chunk's border: the face's plane is the chunk's side
    const int side = octree_size(zox_getv(terrain, NodeDepth));
    const int along = axis == 0 ? a.x : axis == 1 ? a.y : a.z;
    const byte border = along % side == 0;
    count->wrong_border += border;
    if (count->logged < 12) {
        count->logged++;
        byte3 la, lb;
        const entity ca = terrain_chunk_local(world, terrain, a, &la);
        const entity cb = terrain_chunk_local(world, terrain, b, &lb);
        zox_log("[tst] sea_faces:   a water face between [%i %i %i] and [%i %i %i] (axis %c, %s), chunks drawn at depth "
            "[%i] and [%i], its own [%i]", a.x, a.y, a.z, b.x, b.y, b.z, "xyz"[axis], border ? "a chunk border" : "inside",
            zox_valid(ca) ? zox_getv(ca, RenderDepth) : -1, zox_valid(cb) ? zox_getv(cb, RenderDepth) : -1,
            zox_getv(face->chunk, RenderDepth));
    }
}

// each chunk within 2 of the camera: its water faces, the wrong ones counted and the first logged
static void zox_tst_seaf_check_step(ecs* world, entity terrain) {
    const float scale = zox_getv(terrain, BlockScale);
    const int side = octree_size(zox_getv(terrain, NodeDepth));
    const int3 centre = real_position_to_chunk_position(zox_getv(zox_tst_seaf_camera, Position3D), side, scale);
    zox_tst_seaf_count count = { 0 };
    count.logged = zox_tst_seaf_total_wrong ? 12 : 0;   // the first wrong step's logged
    get_block_materials(world, zox_get_parent(world, terrain), count.materials);
    int chunks = 0;
    for (int x = -2; x <= 2; x++) for (int y = -3; y <= 0; y++) for (int z = -2; z <= 2; z++) {
        const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, int3_add(centre, (int3) { x, y, z }));
        if (zox_valid(chunk)) {
            zox_tst_chunk_mesh_faces(world, terrain, chunk, zox_tst_seaf_face, &count);
            chunks++;
        }
    }
    zox_log("[tst] sea_faces: step [%i] at chunk [%i %i %i]: [%i] chunks, [%i] water faces, [%i] with water both sides "
        "([%i] at a chunk border)", zox_tst_seaf_step, centre.x, centre.y, centre.z, chunks, count.faces, count.wrong,
        count.wrong_border);
    zox_tst_seaf_total_faces += count.faces;
    zox_tst_seaf_total_wrong += count.wrong;
    zox_tst_seaf_total_border += count.wrong_border;
    zox_tst_seaf_total_walls += count.walls;
    zox_tst_seaf_total_walls_border += count.walls_border;
    zox_log("[tst] sea_faces:   [%i] walls of water ([%i] at a chunk border)", count.walls, count.walls_border);
}

byte zox_tst_sea_faces_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    TerrainHeights th;
    if (!terrain || !terrain_heights_begin(world, terrain, &th)) {
        return 0;
    }
    const float scale = zox_getv(terrain, BlockScale);
    const int sea = terrain_sea_height * render_distance_y;
    if (!zox_tst_seaf_begin) {
        zox_tst_seaf_begin = zox_current_time;
        if (!zox_tst_sea_find(world, &th, sea, scale, &zox_tst_seaf_spot)) {
            zox_tst_check(0, "no open water near the origin");
            return 1;
        }
        zox_log("[tst] sea_faces: open water at block [%.0fx%.0f], the sea at [%i]", zox_tst_seaf_spot.x / scale,
            zox_tst_seaf_spot.z / scale, sea);
        const float3 eye = float3_add(zox_tst_seaf_spot, (float3) { 0, 8 * scale, 5 * scale });
        zox_tst_seaf_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, zox_tst_seaf_spot), 70,
            viewport_grid_cell(0, 1, 1));
        prefab_add_streamer(world, zox_tst_seaf_camera);
        zox_set_link(world, zox_tst_seaf_camera, StreamLink, terrain);
        zox_setv(zox_tst_seaf_camera, StreamerLevel, 1);
    }
    zox_tst_progress(zox_tst_seaf_step * 1000 + (int) (zox_current_time - zox_tst_seaf_begin));
    zox_tst_waiting = "the land round the camera streamed in and settled";
    zox_tst_seaf_settled = zox_tst_terrain_busy(world, terrain) ? 0 : zox_tst_seaf_settled + 1;
    if (zox_current_time - zox_tst_seaf_begin < 8 || zox_tst_seaf_settled < 30) {
        return 0;
    }
    // settled: checked, then the next step of the walk
    zox_tst_seaf_check_step(world, terrain);
    if (zox_tst_seaf_step >= zox_tst_seaf_steps_count) {
        zox_tst_seaf_step++;
        return 1;
    }
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * scale;
    const int3 move = zox_tst_seaf_steps[zox_tst_seaf_step++];
    zox_setv(zox_tst_seaf_camera, Position3D, float3_add(zox_getv(zox_tst_seaf_camera, Position3D),
        (float3) { move.x * chunk, move.y * chunk, move.z * chunk }));
    zox_tst_seaf_settled = 0;
    zox_tst_seaf_begin = zox_current_time - 6;      // settles again, 2s at least
    return 0;
}

void zox_tst_sea_faces_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] sea_faces [%s meshing]: [%i] steps, [%i] water faces, [%i] with water both sides ([%i] at "
        "a chunk border, [%i] inside one)", zox_chunks3_gpu_meshing ? "gpu" : "cpu", zox_tst_seaf_step,
        zox_tst_seaf_total_faces, zox_tst_seaf_total_wrong, zox_tst_seaf_total_border,
        zox_tst_seaf_total_wrong - zox_tst_seaf_total_border);
    zox_tst_check(zox_tst_seaf_step > zox_tst_seaf_steps_count, "the walk stopped at step [%i]", zox_tst_seaf_step);
    zox_tst_check(zox_tst_seaf_total_faces, "no water faces drawn round the sea");
    zox_tst_check(!zox_tst_seaf_total_wrong, "[%i] water faces with water on both sides ([%i] at chunk borders)",
        zox_tst_seaf_total_wrong, zox_tst_seaf_total_border);
    zox_log("[tst] [metric] sea_faces walls of water (upright, air beside): [%i] ([%i] at chunk borders)",
        zox_tst_seaf_total_walls, zox_tst_seaf_total_walls_border);
    zox_tst_check(!zox_tst_seaf_total_walls_border, "[%i] walls of water at chunk borders: a chunk's water beside its "
        "neighbour's air", zox_tst_seaf_total_walls_border);
}
