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
int zox_tst_tlight_outside[2];
int zox_tst_tlight_over_outside = 0;
byte zox_tst_tlight_quiet = 0;      // a check while waiting: no logs, no totals
double zox_tst_tlight_checked = 0;  // the last quiet check's time
entity zox_tst_tlight_realm = 0;
byte zox_tst_tlight_forced = 0;     // stale at 20s: its chunks' meshes relit by hand, rechecked (missed trigger or not)
float zox_tst_tlight_stale_most = 0;    // the longest a home's faces stayed brighter than their light      // a home's faces against air outside it, and those over their light

static inline byte zox_tst_tlight_in(const zox_tst_tlight_inside* room, int3 p) {
    for (int i = 0; i < room->count; i++) {
        if (int3_equals(room->cells[i], p)) {
            return 1;
        }
    }
    return 0;
}

// a block's light in a channel's tree (zox_light_sky, zox_light_block)
static inline byte zox_tst_tlight_at(ecs* world, entity terrain, int3 block, byte channel) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    const LightOctree* lights = zox_valid(chunk) ? chunk_lights(world, chunk, channel) : NULL;
    return lights ? getv_LightOctree(lights, zox_getv(chunk, NodeDepth), local) : 0;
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

// the most light a solid in the homes' chunks holds, by channel (light lives in air: a solid's should be darklight)
byte zox_tst_tlight_solid_most[2];

// the brightest of the 3x3 air cells in front of a face (its plane through front, across axis): light is the air's, a
//  solid's light isn't seen (its sky light lit corners next to it: the bug)
static inline byte zox_tst_tlight_bound(ecs* world, entity terrain, int3 front, byte axis, byte channel) {
    byte most = 0;
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        int3 p = front;
        if (axis == 0) { p.y += a; p.z += b; }
        else if (axis == 1) { p.x += a; p.z += b; }
        else { p.x += a; p.y += b; }
        const byte l = zox_tst_tlight_at(world, terrain, p, channel);
        if (terrain_voxel_at(world, terrain, p) != 0) {
            const byte c = channel == zox_light_block;
            zox_tst_tlight_solid_most[c] = l > zox_tst_tlight_solid_most[c] ? l : zox_tst_tlight_solid_most[c];
            continue;
        }
        most = l > most ? l : most;
    }
    return most;
}

// a face from its 4 corners (cells, the chunk's) and its brightest corners, sky's and blocks': checked if in front of
//  the inside
static inline void zox_tst_tlight_face(ecs* world, entity terrain, int3 origin, const float3* c, byte sky, byte block,
    int* faces, int* over, byte* most_sky, byte* most_block)
{
    byte axis = 3;
    for (byte a = 0; a < 3; a++) {
        const float v = a == 0 ? c[0].x : a == 1 ? c[0].y : c[0].z;
        byte same = 1;
        for (byte k = 1; k < 4; k++) {
            same &= (a == 0 ? c[k].x : a == 1 ? c[k].y : c[k].z) == v;
        }
        if (same) {
            axis = a;
        }
    }
    if (axis == 3) {
        return;
    }
    const float3 mid = { (c[0].x + c[2].x) * 0.5f, (c[0].y + c[2].y) * 0.5f, (c[0].z + c[2].z) * 0.5f };
    int3 cell = { origin.x + (int) floorf(mid.x), origin.y + (int) floorf(mid.y), origin.z + (int) floorf(mid.z) };
    // the face lies on a cell boundary along its axis: the cells either side, the inside one its front
    int3 behind = cell;
    if (axis == 0) behind.x -= 1;
    else if (axis == 1) behind.y -= 1;
    else behind.z -= 1;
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
    int* counts = inside ? faces : zox_tst_tlight_outside;
    counts[0]++;
    *most_sky = sky > *most_sky ? sky : *most_sky;
    *most_block = block > *most_block ? block : *most_block;
    const byte bound_sky = zox_tst_tlight_bound(world, terrain, front, axis, zox_light_sky);
    const byte bound_block = zox_tst_tlight_bound(world, terrain, front, axis, zox_light_block);
    if (sky > bound_sky + 1 || block > bound_block + 1) {
        int* overs = inside ? over : &zox_tst_tlight_outside[1];
        if (*overs < 8 && !zox_tst_tlight_quiet) {
            // where in its chunk (an edge: its neighbour's light), the meshed and the trees' values round it
            byte3 local;
            terrain_chunk_local(world, terrain, front, &local);
            zox_log("[tst] town_light:   %s: a face in front of [%i %i %i] (local %i %i %i, axis %c): sky [%i] over its "
                "air's [%i], blocks' [%i] over [%i]", inside ? "inside" : "outside", front.x, front.y, front.z, local.x,
                local.y, local.z, "xyz"[axis], sky, bound_sky, block, bound_block);
            // its 3x3 in front: sky light, # solid; and each cell's chunk's drawn depth
            char cells[256];
            int m = 0;
            for (int a = -1; a <= 1; a++) {
                for (int b = -1; b <= 1; b++) {
                    int3 q = front;
                    if (axis == 0) { q.y += a; q.z += b; }
                    else if (axis == 1) { q.x += a; q.z += b; }
                    else { q.x += a; q.y += b; }
                    byte3 ql;
                    const entity qc = terrain_chunk_local(world, terrain, q, &ql);
                    m += snprintf(cells + m, sizeof(cells) - m, " %3i%s/d%i", zox_tst_tlight_at(world, terrain, q, zox_light_sky),
                        terrain_voxel_at(world, terrain, q) ? "#" : "", zox_valid(qc) ? zox_getv(qc, RenderDepth) : -1);
                }
                m += snprintf(cells + m, sizeof(cells) - m, " |");
            }
            zox_log("[tst] town_light:     3x3 sky (# solid, /d its chunk's drawn depth):%s", cells);
            // the blocks in it: which, open (doors), lit
            for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
                int3 q = front;
                if (axis == 0) { q.y += a; q.z += b; }
                else if (axis == 1) { q.x += a; q.z += b; }
                else { q.x += a; q.y += b; }
                const int v = terrain_voxel_at(world, terrain, q);
                if (v) {
                    const entity blk = realm_voxel_block(world, zox_tst_tlight_realm, v);
                    zox_log("[tst] town_light:       [%i %i %i] voxel [%i] [%s] open [%i] sky [%i]", q.x, q.y, q.z, v,
                        zox_valid(blk) ? zox_getn(blk) : "?", terrain_active_at(world, terrain, q),
                        zox_tst_tlight_at(world, terrain, q, zox_light_sky));
                }
            }
        }
        (*overs)++;
    }
}

// the faces of a chunk's full detail meshes in front of the inside
static inline void zox_tst_tlight_chunk(ecs* world, entity terrain, entity chunk, int* faces, int* over, byte* most_sky,
    byte* most_block)
{
    const byte depth = zox_getv(terrain, NodeDepth);
    const int side = octree_size(depth);
    const int3 cp = zox_getv(chunk, ChunkPosition);
    const int3 origin = { cp.x * side, cp.y * side, cp.z * side };
    const float block_scale = zox_getv(terrain, BlockScale);
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    for (uint i = 0; i < count; i++) {
        const entity mesh = meshes[i];
        if (zox_has(mesh, Disabled) || zox_getv(mesh, RenderDepth) != depth) {
            continue;
        }
        if (zox_has(mesh, GpuMesh)) {
            if (!zox_getv(mesh, MeshRenderCount) || !zox_getv(mesh, VaoGPULink)) {
                continue;
            }
            uint indices = 0;
            if (!zox_gpu_storage_read(zox_getv(mesh, MeshCommandGPULink).x, 0, sizeof(uint), &indices)) {
                continue;
            }
            uint n = indices / 6;
            n = n > zox_getv(mesh, MeshFaceRoom) ? zox_getv(mesh, MeshFaceRoom) : n;
            float4* vertices = n ? malloc((size_t) n * 4 * sizeof(float4)) : NULL;
            uint* lights = n ? malloc((size_t) n * 4 * 2 * sizeof(uint)) : NULL;
            const int over_before = *over;
            if (vertices && lights && zox_gpu_storage_read(zox_getv(mesh, MeshGPULink).y, 0, (size_t) n * 4 * sizeof(float4), vertices) &&
                zox_gpu_storage_read(zox_getv(mesh, ColorsGPULink), 0, (size_t) n * 4 * 2 * sizeof(uint), lights)) {
                for (uint f = 0; f < n; f++) {
                    float3 c[4];
                    for (byte k = 0; k < 4; k++) {
                        c[k] = (float3) { vertices[f * 4 + k].x, vertices[f * 4 + k].y, vertices[f * 4 + k].z };
                    }
                    // each vertex holds its face's 4 corners, a byte each: the sky's uint then blocks'
                    byte sky = 0, block = 0;
                    for (byte k = 0; k < 4; k++) {
                        const byte s = (lights[f * 4 * 2] >> (k * 8)) & 255, b = (lights[f * 4 * 2 + 1] >> (k * 8)) & 255;
                        sky = s > sky ? s : sky;
                        block = b > block ? b : block;
                    }
                    zox_tst_tlight_face(world, terrain, origin, c, sky, block, faces, over, most_sky, most_block);
                }
            }
            if (*over > over_before && !zox_tst_tlight_quiet) {
                // the neighbours its grid had lights for when built (27 bits, 13 itself): a missing one's border cells
                //  were restored from its last build (smooth_grid_keep_border)
                zox_log("[tst] town_light:   its chunk [%i %i %i] gpu mesh: lights present [%x] of [7ffffff]", cp.x, cp.y,
                    cp.z, zox_getv(mesh, GridLightsPresent));
            }
            free(vertices);
            free(lights);
            continue;
        }
        const MeshVertices* vertices = zox_has(mesh, MeshVertices) ? zox_get(mesh, MeshVertices) : NULL;
        const MeshColors* colors = zox_has(mesh, MeshColors) ? zox_get(mesh, MeshColors) : NULL;
        if (!vertices || !colors || colors->length < vertices->length) {
            continue;
        }
        for (int f = 0; f < vertices->length / 4; f++) {
            float3 c[4];
            byte sky = 0, block = 0;
            for (byte k = 0; k < 4; k++) {
                const float3 v = vertices->value[f * 4 + k];
                c[k] = (float3) { v.x / block_scale, v.y / block_scale, v.z / block_scale };
                const color col = colors->value[f * 4 + k];
                sky = col.r > sky ? col.r : sky;
                block = col.g > block ? col.g : block;
            }
            zox_tst_tlight_face(world, terrain, origin, c, sky, block, faces, over, most_sky, most_block);
        }
    }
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
        const byte s = zox_tst_tlight_at(world, terrain, zox_tst_tlight_room.cells[i], zox_light_sky);
        const byte b = zox_tst_tlight_at(world, terrain, zox_tst_tlight_room.cells[i], zox_light_block);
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
    int faces = 0, over = 0;
    byte most_sky = 0, most_block = 0;
    zox_tst_tlight_outside[0] = zox_tst_tlight_outside[1] = 0;
    for (int j = 0; j < chunks_count; j++) {
        zox_tst_tlight_chunk(world, terrain, chunks[j], &faces, &over, &most_sky, &most_block);
    }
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
