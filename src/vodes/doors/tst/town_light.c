// game test: town_light (bsh/game_tests/run.sh town_light), a town's homes lit inside as their light trees say: no
//  face inside a home brighter than the light in front of it (play test 2026-11-28: house corners and edges lit bright
//  in the day, doors shut, gone at night: the sky's light)
//  - the player's game; each home near the player with a glow stone in its roof (home_door.c's finder): the player
//    walked onto its roof, its chunks meshed at full detail
//  - its inside: air flooded from under its glow stone (a cap: an open home floods out, skipped)
//  - each face of a mesh in front of its inside (its front cell inside): its corner lights as meshed (gpu: its vertex
//    lights buffer, the sky's corners then blocks'; cpu: its colours, the sky's r, blocks' g), against the brightest of
//    the 3x3 cells in front of it in the light trees: a corner is an average of those, never brighter
//  - and every face against air in its chunks, outside it, the same (counted apart)
//  - logs each home: its inside's brightest air, sky and blocks', its faces' brightest corners, how many over, the first
//  - each home checked every second from 2s till none's over (how long it lasted logged), at 20s: its meshes relit by
//    hand (BuildMeshColors) and checked again, a missed relight told from wrong light
//  - an offender's log: where in its chunk, its 3x3 in front (sky light, # solid, its chunk's drawn depth), the blocks
//  - found (2026-11-28): solids holding sky light from before their chunk's voxels were made (a neighbour's flood into
//    it while generating, a town's roof written over it), a corner beside one averaged it in; fixed by clearing a
//    chunk's lights at its light stage (lights3 relight.c chunk_lights_clear), tst generated_dark the fast one
//  - zox_tst_seed=1689314198 failed every run before (home 4)
//  - run: bash bsh/game_tests/run.sh town_light (--vulkan for gpu meshing, as play)
#define zox_tst_tlight_inside_max 1024
typedef struct {
    int3 cells[zox_tst_tlight_inside_max];
    int count;
} zox_tst_tlight_inside;
zox_tst_tlight_inside zox_tst_tlight_room;
int zox_tst_tlight_home = 0;
byte zox_tst_tlight_stage = 0;
double zox_tst_tlight_time = 0;
int zox_tst_tlight_over = 0, zox_tst_tlight_faces = 0, zox_tst_tlight_homes = 0;
int zox_tst_tlight_outside[2];      // a home's faces against air outside it, and those over their light
int zox_tst_tlight_over_outside = 0;
byte zox_tst_tlight_quiet = 0;      // a check while waiting: no logs, no totals
double zox_tst_tlight_checked = 0;  // the last quiet check's time
entity zox_tst_tlight_realm = 0;
byte zox_tst_tlight_forced = 0;     // stale at 20s: its chunks' meshes relit by hand, rechecked (missed trigger or not)
float zox_tst_tlight_stale_most = 0;    // the longest a home's faces stayed brighter than their light

static inline byte zox_tst_tlight_in(const zox_tst_tlight_inside* room, int3 p) {
    for (int i = 0; i < room->count; i++) {
        if (int3_equals(room->cells[i], p)) {
            return 1;
        }
    }
    return 0;
}

// its inside: air from start, 6 ways, false if it floods past the cap (open to outside)
static inline byte zox_tst_tlight_flood(ecs* world, entity terrain, int3 start, zox_tst_tlight_inside* room) {
    room->count = 0;
    if (terrain_voxel_at(world, terrain, start) != 0) {
        return 0;
    }
    room->cells[room->count++] = start;
    for (int i = 0; i < room->count; i++) {
        for (byte d = 0; d < 6; d++) {
            const sbyte3 o = neighbor_offsets[d];
            const int3 n = { room->cells[i].x + o.x, room->cells[i].y + o.y, room->cells[i].z + o.z };
            if (terrain_voxel_at(world, terrain, n) != 0 || zox_tst_tlight_in(room, n)) {
                continue;
            }
            if (room->count >= zox_tst_tlight_inside_max) {
                return 0;
            }
            room->cells[room->count++] = n;
        }
    }
    return 1;
}

// the most light a solid beside a checked face holds, by channel (light lives in air: a solid's should be darklight)
byte zox_tst_tlight_solid_most[2];

// a 3x3 in front of a face, across axis: its cell at a, b
static inline int3 zox_tst_tlight_plane(int3 front, byte axis, int a, int b) {
    if (axis == 0) return (int3) { front.x, front.y + a, front.z + b };
    if (axis == 1) return (int3) { front.x + a, front.y, front.z + b };
    return (int3) { front.x + a, front.y + b, front.z };
}

// an offender's 3x3 in front, logged: sky light, # solid, its chunk's drawn depth; and the blocks in it
static inline void zox_tst_tlight_log_plane(ecs* world, entity terrain, int3 front, byte axis) {
    char cells[256];
    int m = 0;
    for (int a = -1; a <= 1; a++) {
        for (int b = -1; b <= 1; b++) {
            const int3 q = zox_tst_tlight_plane(front, axis, a, b);
            byte3 ql;
            const entity qc = terrain_chunk_local(world, terrain, q, &ql);
            m += snprintf(cells + m, sizeof(cells) - m, " %3i%s/d%i", zox_tst_light_at(world, terrain, q, zox_light_sky),
                terrain_voxel_at(world, terrain, q) ? "#" : "", zox_valid(qc) ? zox_getv(qc, RenderDepth) : -1);
        }
        m += snprintf(cells + m, sizeof(cells) - m, " |");
    }
    zox_log("[tst] town_light:     3x3 sky (# solid, /d its chunk's drawn depth):%s", cells);
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        const int3 q = zox_tst_tlight_plane(front, axis, a, b);
        const int v = terrain_voxel_at(world, terrain, q);
        if (v) {
            const entity blk = realm_voxel_block(world, zox_tst_tlight_realm, v);
            zox_log("[tst] town_light:       [%i %i %i] voxel [%i] [%s] open [%i] sky [%i]", q.x, q.y, q.z, v,
                zox_valid(blk) ? zox_getn(blk) : "?", terrain_active_at(world, terrain, q),
                zox_tst_light_at(world, terrain, q, zox_light_sky));
        }
    }
}

// a home's faces counted: in front of its inside, their brightest corners, those over their light
typedef struct {
    int faces;
    int over;
    byte most_sky;
    byte most_block;
} zox_tst_tlight_count;

// a face (zox_tst_chunk_mesh_faces): checked if against the inside, or against air outside it (counted apart)
static void zox_tst_tlight_face(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    zox_tst_tlight_count* count = data;
    int3 cell, behind;
    const byte axis = zox_tst_mesh_face_cells(face, &cell, &behind);
    if (axis == 3) {
        return;
    }
    // its front: the inside's cell, else the air either side (outside: every face in the home's chunks)
    const byte inside = zox_tst_tlight_in(&zox_tst_tlight_room, cell) || zox_tst_tlight_in(&zox_tst_tlight_room, behind);
    int3 front = zox_tst_tlight_in(&zox_tst_tlight_room, cell) ? cell : behind;
    if (!inside) {
        const byte cell_air = terrain_voxel_at(world, terrain, cell) == 0, behind_air = terrain_voxel_at(world, terrain, behind) == 0;
        if (cell_air == behind_air) {
            return;     // between two airs or two solids: not a face against air (water, a lod's)
        }
        front = cell_air ? cell : behind;
    }
    if (inside) {
        count->faces++;
        count->most_sky = face->sky > count->most_sky ? face->sky : count->most_sky;
        count->most_block = face->block > count->most_block ? face->block : count->most_block;
    } else {
        zox_tst_tlight_outside[0]++;
    }
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        const int3 q = zox_tst_tlight_plane(front, axis, a, b);
        if (terrain_voxel_at(world, terrain, q)) {
            for (byte c = 0; c < 2; c++) {
                const byte l = zox_tst_light_at(world, terrain, q, c ? zox_light_block : zox_light_sky);
                zox_tst_tlight_solid_most[c] = l > zox_tst_tlight_solid_most[c] ? l : zox_tst_tlight_solid_most[c];
            }
        }
    }
    const byte bound_sky = zox_tst_face_light_bound(world, terrain, front, axis, zox_light_sky);
    const byte bound_block = zox_tst_face_light_bound(world, terrain, front, axis, zox_light_block);
    if (face->sky <= bound_sky + 1 && face->block <= bound_block + 1) {
        return;
    }
    int* overs = inside ? &count->over : &zox_tst_tlight_outside[1];
    if (*overs < 8 && !zox_tst_tlight_quiet) {
        // where in its chunk (an edge: its neighbour's light), the trees' values round it
        byte3 local;
        terrain_chunk_local(world, terrain, front, &local);
        zox_log("[tst] town_light:   %s: a face in front of [%i %i %i] (local %i %i %i, axis %c): sky [%i] over its "
            "air's [%i], blocks' [%i] over [%i]", inside ? "inside" : "outside", front.x, front.y, front.z, local.x,
            local.y, local.z, "xyz"[axis], face->sky, bound_sky, face->block, bound_block);
        zox_tst_tlight_log_plane(world, terrain, front, axis);
    }
    (*overs)++;
}

// a home checked: its inside's air and the faces in front of it; returns its faces over their light (-1 open)
static inline int zox_tst_tlight_check_home(ecs* world, entity terrain, int index) {
    const zox_tst_hdoor_home* home = &zox_tst_hdoor[index];
    const int3 under = { home->glow.x, home->glow.y - 1, home->glow.z };
    if (!zox_tst_tlight_flood(world, terrain, under, &zox_tst_tlight_room)) {
        if (!zox_tst_tlight_quiet) {
            zox_log("[tst] town_light: home [%i] at [%i %i %i]: open (its inside floods out), skipped", index,
                home->glow.x, home->glow.y, home->glow.z);
        }
        return -1;
    }
    byte air_sky = 0, air_block = 0;
    for (int i = 0; i < zox_tst_tlight_room.count; i++) {
        const byte s = zox_tst_light_at(world, terrain, zox_tst_tlight_room.cells[i], zox_light_sky);
        const byte b = zox_tst_light_at(world, terrain, zox_tst_tlight_room.cells[i], zox_light_block);
        air_sky = s > air_sky ? s : air_sky;
        air_block = b > air_block ? b : air_block;
    }
    // the chunks its inside is in
    entity chunks[16];
    int chunks_count = 0;
    for (int i = 0; i < zox_tst_tlight_room.count; i++) {
        for (byte d = 0; d < 7; d++) {
            const sbyte3 o = d < 6 ? neighbor_offsets[d] : (sbyte3) { 0, 0, 0 };
            const int3 p = { zox_tst_tlight_room.cells[i].x + o.x, zox_tst_tlight_room.cells[i].y + o.y,
                zox_tst_tlight_room.cells[i].z + o.z };
            byte3 local;
            const entity chunk = terrain_chunk_local(world, terrain, p, &local);
            byte known = !zox_valid(chunk);
            for (int j = 0; j < chunks_count && !known; j++) {
                known = chunks[j] == chunk;
            }
            if (!known && chunks_count < 16) {
                chunks[chunks_count++] = chunk;
            }
        }
    }
    zox_tst_tlight_count count = { 0 };
    zox_tst_tlight_outside[0] = zox_tst_tlight_outside[1] = 0;
    for (int j = 0; j < chunks_count; j++) {
        zox_tst_chunk_mesh_faces(world, terrain, chunks[j], zox_tst_tlight_face, &count);
    }
    const int faces = count.faces, over = count.over;
    const byte most_sky = count.most_sky, most_block = count.most_block;
    if (zox_tst_tlight_quiet) {
        return over + zox_tst_tlight_outside[1];
    }
    zox_log("[tst] town_light: home [%i] at [%i %i %i]: inside [%i] cells, its air sky [%i] blocks [%i]; [%i] faces in "
        "front of it, their corners sky [%i] blocks [%i], [%i] brighter than the light in front of them; outside in its "
        "chunks [%i] faces against air, [%i] brighter", index, home->glow.x, home->glow.y, home->glow.z,
        zox_tst_tlight_room.count, air_sky, air_block, faces, most_sky, most_block, over, zox_tst_tlight_outside[0],
        zox_tst_tlight_outside[1]);
    zox_tst_tlight_over_outside += zox_tst_tlight_outside[1];
    zox_tst_tlight_homes++;
    zox_tst_tlight_faces += faces;
    zox_tst_tlight_over += over;
    return over + zox_tst_tlight_outside[1];
}

byte zox_tst_town_light_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity realm = zox_get_link(world, character, RealmLink);
    zox_tst_tlight_realm = realm;
    zox_tst_progress(zox_tst_tlight_stage * 1000 + zox_tst_tlight_home * 10 + (int) (zox_current_time - zox_tst_tlight_time));
    if (zox_tst_tlight_stage == 0) {
        zox_tst_waiting = "a town's homes, lights flooded";
        if (!zox_tst_tlight_time) {
            zox_tst_tlight_time = zox_current_time;
        }
        if (zox_current_time - zox_tst_tlight_time < 3) {
            return 0;
        }
        zox_tst_hdoor_find(world, terrain, realm);
        zox_log("[tst] town_light: [%i] homes with a glow stone and a door", zox_tst_hdoor_count);
        if (!zox_tst_hdoor_count) {
            return 1;
        }
        zox_tst_tlight_stage = 1;
        zox_tst_tlight_time = 0;
        return 0;
    }
    // walk onto each home's roof, wait for its chunks to mesh at full detail, check it
    if (zox_tst_tlight_home >= zox_tst_hdoor_count) {
        return 1;
    }
    const zox_tst_hdoor_home* home = &zox_tst_hdoor[zox_tst_tlight_home];
    const float block = zox_getv(terrain, BlockScale);
    if (!zox_tst_tlight_time) {
        zox_setv(character, Position3D, ((float3) { (home->glow.x + 0.5f) * block, (home->glow.y + 2.5f) * block,
            (home->glow.z + 0.5f) * block }));
        if (zox_has(character, Velocity3D)) {
            zox_setv(character, Velocity3D, float3_zero);
        }
        zox_tst_tlight_time = zox_current_time;
    }
    // checked each second from 2s: once none's brighter than its light (its meshes caught up with the light), or 20s,
    //  checked and logged; how long it took is how long a player sees it
    zox_tst_waiting = "a home's faces as bright as their light";
    const double waited = zox_current_time - zox_tst_tlight_time;
    if (waited < 2 || (waited < 20 && zox_current_time - zox_tst_tlight_checked < 1)) {
        return 0;
    }
    zox_tst_tlight_checked = zox_current_time;
    zox_tst_tlight_quiet = 1;
    const int over = zox_tst_tlight_check_home(world, terrain, zox_tst_tlight_home);
    zox_tst_tlight_quiet = 0;
    if (over > 0 && waited < 20) {
        return 0;
    }
    // still stale: relight its chunks' meshes by hand (BuildMeshColors, as a light change does), and once more after
    if (over > 0 && !zox_tst_tlight_forced) {
        const zox_tst_hdoor_home* h = &zox_tst_hdoor[zox_tst_tlight_home];
        for (int x = -24; x <= 24; x += 8) for (int y = -16; y <= 8; y += 8) for (int z = -24; z <= 24; z += 8) {
            byte3 local;
            const entity chunk = terrain_chunk_local(world, terrain, (int3) { h->glow.x + x, h->glow.y + y, h->glow.z + z }, &local);
            entity meshes[zox_chunk_meshes_max];
            const uint count = zox_valid(chunk) ? get_chunk_meshes(world, chunk, meshes) : 0;
            for (uint m = 0; m < count; m++) {
                zox_add(meshes[m], BuildMeshColors);
            }
        }
        zox_log("[tst] town_light: home [%i] stale [%i] faces at 20s, its meshes relit by hand", zox_tst_tlight_home, over);
        zox_tst_tlight_forced = 1;
        zox_tst_tlight_time = zox_current_time - 17;    // checked again in 3s
        return 0;
    }
    if (zox_tst_tlight_forced) {
        zox_log("[tst] town_light: home [%i] relit by hand: [%i] faces still over", zox_tst_tlight_home, over);
        zox_tst_tlight_forced = 0;
    }
    zox_log("[tst] town_light: home [%i] its faces' light caught up after [%.1fs]", zox_tst_tlight_home, waited);
    zox_tst_tlight_stale_most = waited > zox_tst_tlight_stale_most ? waited : zox_tst_tlight_stale_most;
    zox_tst_tlight_check_home(world, terrain, zox_tst_tlight_home);
    zox_tst_tlight_home++;
    zox_tst_tlight_time = 0;
    return 0;
}

void zox_tst_town_light_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] town_light [%s meshing]: [%i] homes checked, [%i] faces inside, [%i] brighter than their light, "
        "[%i] round them; solids beside faces hold sky [%i] blocks [%i]; the longest stale [%.1fs]",
        zox_chunks3_gpu_meshing ? "gpu" : "cpu", zox_tst_tlight_homes, zox_tst_tlight_faces, zox_tst_tlight_over,
        zox_tst_tlight_over_outside, zox_tst_tlight_solid_most[0], zox_tst_tlight_solid_most[1], zox_tst_tlight_stale_most);
    zox_tst_check(zox_tst_hdoor_count, "no homes with a glow stone and a door");
    zox_tst_check(zox_tst_tlight_homes, "no closed homes checked");
    zox_tst_check(zox_tst_tlight_faces, "no faces found inside the homes");
    zox_tst_check(!zox_tst_tlight_over, "[%i] faces inside homes brighter than the light in front of them",
        zox_tst_tlight_over);
    zox_tst_check(!zox_tst_tlight_over_outside, "[%i] faces round homes brighter than the light in front of them",
        zox_tst_tlight_over_outside);
}
