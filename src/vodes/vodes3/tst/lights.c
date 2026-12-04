// tst: block_vox_lights, minivoxes (block voxes) are lit like the terrain around them, and relit when it changes
//  - a hand-built top chunk in the chunk3 parent fixture: eight minivoxes over a solid floor, no game or streaming
//  - lit: every settled minivox's Brightness matches the light around it (get_block_vox_brightness),
//    and some are bright (sunlit grass isn't left at darklight)
//  - relit: the chunk's lights are set to darklight and marked dirty, then its minivoxes and own terrain meshes
//    darken (block_vox_lights_system, chunk_colors_trigger_system), waited on by their dirty and build states
//  - run: bash bsh/tst.sh block_vox_lights

#define zox_tst_bvl_min_voxes 8

byte zox_tst_bvl_stage = 0;
entity zox_tst_bvl_chunk = 0;
float zox_tst_bvl_colors_before = 0;
int zox_tst_bvl_voxes = 0;          // settled minivoxes checked
int zox_tst_bvl_stale = 0;          // their Brightness didn't match their light
int zox_tst_bvl_bright = 0;         // lit above darklight
int zox_tst_bvl_relit_dark = 0;     // inner minivoxes of the darkened chunk that went dark
int zox_tst_bvl_relit_total = 0;
int zox_tst_bvl_relit_stale = 0;    // their Brightness didn't match their light after relighting
int zox_tst_bvl_darkens = 0;        // times the chunk was darkened (the lights refilled it before)
#define zox_tst_bvl_max_darkens 5

// sets chunk's lights to darklight and marks them changed, like the light going out
static inline void zox_tst_bvl_darken(ecs* world, entity chunk) {
    LightOctree* lights = zox_getm(chunk, LightOctree);
    collapse_LightOctree(lights);
    lights->value = darklight;
    zox_setv(chunk, LightOctreeDirty, zox_dirty_trigger);
    zox_tst_bvl_darkens++;
}
float zox_tst_bvl_colors_after = 0;

static inline byte zox_tst_bvl_is_block_vox(ecs* world, entity e) {
    return zox_has(e, VoxelLocalPosition) && zox_has(e, Brightness);
}

// lights of chunk and its neighbors have settled
static inline byte zox_tst_bvl_chunk_settled(ecs* world, entity chunk) {
    if (!zox_has(chunk, LightOctree) || !zox_has(chunk, LightOctreeDirty) || zox_getv(chunk, LightOctreeDirty)) {
        return 0;
    }
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    for (byte j = 0; j < chunk_neighbors_length; j++) {
        const entity n = neighbors->value[j];
        if (zox_valid(n) && zox_has(n, LightOctreeDirty) && zox_getv(n, LightOctreeDirty)) {
            return 0;
        }
    }
    return 1;
}

typedef struct {
    double total;
    int count;
} zox_tst_bvl_mesh_light;

static inline void zox_tst_bvl_mesh_color(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) world;
    (void) terrain;
    zox_tst_bvl_mesh_light* light = data;
    light->total += face->sky;
    light->count++;
}

// average sky light of the chunk's drawn terrain faces, on the cpu or gpu
static inline float zox_tst_bvl_mesh_colors(ecs* world, entity chunk) {
    zox_tst_bvl_mesh_light light = { 0 };
    zox_tst_chunk_mesh_faces(world, zox_tst_chunks_parent, chunk, zox_tst_bvl_mesh_color, &light);
    return light.count ? (float) (light.total / light.count) : 0;
}

// counts settled minivoxes, and the ones whose Brightness is stale
static inline void zox_tst_bvl_scan(ecs* world, entity* best_chunk) {
    zox_tst_bvl_voxes = 0;
    zox_tst_bvl_stale = 0;
    zox_tst_bvl_bright = 0;
    int best_count = 0;
    const float dark = block_vox_light_to_brightness(darklight);
    iter it2 = zox_children(world, zox_tst_chunks_parent);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity chunk = it2.entities[j];
            if (!zox_has(chunk, Chunk3) || !zox_tst_bvl_chunk_settled(world, chunk)) {
                continue;
            }
            int count = 0;
            iter it3 = zox_children(world, chunk);
            while (zox_children_next(it3)) {
                for (int k = 0; k < it3.count; k++) {
                    const entity e = it3.entities[k];
                    if (!zox_tst_bvl_is_block_vox(world, e)) {
                        continue;
                    }
                    const float expected = get_block_vox_brightness(world, chunk, zox_getv(e, VoxelLocalPosition), zox_light_sky);
                    const float brightness = zox_getv(e, Brightness);
                    zox_tst_bvl_voxes++;
                    zox_tst_bvl_stale += fabsf(brightness - expected) > 0.001f;
                    zox_tst_bvl_bright += brightness > dark + 0.01f;
                    count++;
                }
            }
            // darkened later, so it needs built, lit meshes (offscreen chunks may not have built theirs yet)
            if (count > best_count && zox_tst_bvl_mesh_colors(world, chunk) > darklight * 1.5f) {
                best_count = count;
                *best_chunk = chunk;
            }
        }
    }
}

// minivoxes not on the chunk's border, their light only comes from this chunk
static inline void zox_tst_bvl_count_relit(ecs* world, entity chunk) {
    zox_tst_bvl_relit_dark = 0;
    zox_tst_bvl_relit_total = 0;
    zox_tst_bvl_relit_stale = 0;
    const int length = octree_size(zox_getv(chunk, NodeDepth));
    const float dark = block_vox_light_to_brightness(darklight);
    iter it2 = zox_children(world, chunk);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity e = it2.entities[j];
            if (!zox_tst_bvl_is_block_vox(world, e)) {
                continue;
            }
            const byte3 p = zox_getv(e, VoxelLocalPosition);
            const float expected = get_block_vox_brightness(world, chunk, p, zox_light_sky);
            zox_tst_bvl_relit_stale += fabsf(zox_getv(e, Brightness) - expected) > 0.001f;
            if (p.x == 0 || p.y == 0 || p.z == 0 || p.x == length - 1 || p.y == length - 1 || p.z == length - 1) {
                continue;
            }
            zox_tst_bvl_relit_total++;
            zox_tst_bvl_relit_dark += fabsf(zox_getv(e, Brightness) - dark) < 0.001f;
        }
    }
}

static inline byte zox_tst_bvl_block(ecs* world) {
    const BlockLinks* blocks = zox_get(zox_tst_chunks_realm, BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        const entity block = blocks->value[i];
        if (!zox_valid(block) || !zox_has(block, BlockVox) || !zox_has(block, BlockPrefabLink)) {
            continue;
        }
        const entity prefab = zox_getv(block, BlockPrefabLink);
        if (zox_valid(prefab) && zox_valid(zox_get_link(world, block, ModelLink))) {
            return zox_getv(block, BlockIndex);
        }
    }
    return 0;
}

byte zox_tst_block_vox_lights_ready(ecs* world) {
    if (zox_tst_bvl_stage == 0) {
        zox_tst_waiting = "the manual chunk fixture";
        if (!zox_tst_chunk3_parent_ready(world)) {
            return 0;
        }
        const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        const byte vox = zox_tst_bvl_block(world);
        zox_tst_check(solid, "the fixture realm has no solid block");
        zox_tst_check(vox, "the fixture realm has no block vox");
        if (!solid || !vox) {
            return 1;
        }
        zox_tst_bvl_chunk = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
        zox_add(zox_tst_bvl_chunk, TerrainChunk);
        zox_add(zox_tst_bvl_chunk, CanVodes);
        VoxelNodeQueue* queue = zox_getm(zox_tst_bvl_chunk, VoxelNodeQueue);
        for (byte x = 2; x <= 8; x++) for (byte z = 2; z <= 8; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = solid, .position = { x, 3, z } });
        }
        for (byte x = 4; x <= 5; x++) for (byte y = 4; y <= 5; y++) for (byte z = 4; z <= 5; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = vox, .position = { x, y, z } });
        }
        zox_tst_bvl_stage = 1;
        return 0;
    }
    if (zox_tst_bvl_stage == 1) {
        zox_tst_waiting = "the fixture's minivoxes and lit meshes";
        if (!zox_tst_chunk3_parent_ready(world)) {
            return 0;
        }
        entity chunk = 0;
        zox_tst_bvl_scan(world, &chunk);
        zox_tst_progress(zox_tst_bvl_voxes);
        if (zox_tst_bvl_voxes < zox_tst_bvl_min_voxes || zox_tst_bvl_stale || !chunk) {
            return 0;
        }
        zox_log("[tst] lit: [%i] settled minivoxes, [%i] stale, [%i] brighter than darklight",
            zox_tst_bvl_voxes, zox_tst_bvl_stale, zox_tst_bvl_bright);
        zox_tst_bvl_chunk = chunk;
        zox_tst_bvl_colors_before = zox_tst_bvl_mesh_colors(world, chunk);
        zox_tst_bvl_darken(world, chunk);
        zox_log("[tst] darkened [%s], its mesh colors average [%.1f]", zox_getn(chunk), zox_tst_bvl_colors_before);
        zox_tst_bvl_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the darkened chunk's minivoxes and meshes to relight";
    zox_tst_progress(zox_tst_bvl_relit_dark * 100 + zox_tst_bvl_darkens);
    if (!zox_valid(zox_tst_bvl_chunk)) {
        return 1;
    }
    const byte settled = zox_tst_chunk3_parent_ready(world) != 0;
    zox_tst_bvl_count_relit(world, zox_tst_bvl_chunk);
    zox_tst_bvl_colors_after = zox_tst_bvl_mesh_colors(world, zox_tst_bvl_chunk);
    const byte minivoxes_dark = !zox_tst_bvl_relit_stale && zox_tst_bvl_relit_dark * 2 > zox_tst_bvl_relit_total;
    if (settled && !zox_tst_bvl_relit_stale && !minivoxes_dark && zox_tst_bvl_relit_total &&
        zox_tst_bvl_darkens < zox_tst_bvl_max_darkens)
    {
        zox_log("[tst] the lights refilled [%s], darkening it again", zox_getn(zox_tst_bvl_chunk));
        zox_tst_bvl_darken(world, zox_tst_bvl_chunk);
        return 0;
    }
    return settled;
}

void zox_tst_block_vox_lights_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_bvl_voxes >= zox_tst_bvl_min_voxes, "only [%i] settled minivoxes", zox_tst_bvl_voxes);
    zox_tst_check(!zox_tst_bvl_stale, "[%i] of [%i] minivoxes have a stale Brightness", zox_tst_bvl_stale, zox_tst_bvl_voxes);
    zox_tst_check(zox_tst_bvl_bright, "none of [%i] minivoxes are brighter than darklight", zox_tst_bvl_voxes);
    zox_tst_check(zox_valid(zox_tst_bvl_chunk), "the darkened chunk is gone");
    zox_log("[tst] relit: [%i/%i] inner minivoxes dark, mesh colors [%.1f] -> [%.1f]",
        zox_tst_bvl_relit_dark, zox_tst_bvl_relit_total, zox_tst_bvl_colors_before, zox_tst_bvl_colors_after);
    zox_tst_check(!zox_tst_bvl_relit_stale,
        "[%i] of the darkened chunk's minivoxes have a stale Brightness", zox_tst_bvl_relit_stale);
    zox_tst_check(zox_tst_bvl_relit_total && zox_tst_bvl_relit_dark * 2 > zox_tst_bvl_relit_total,
        "only [%i] of [%i] inner minivoxes went dark after their chunk's lights did", zox_tst_bvl_relit_dark, zox_tst_bvl_relit_total);
    zox_tst_check(zox_tst_bvl_colors_before > darklight * 1.5f,
        "the darkened chunk's meshes were already dark [%.1f], pick a lit chunk", zox_tst_bvl_colors_before);
    zox_tst_check(zox_tst_bvl_colors_after < zox_tst_bvl_colors_before * 0.75f,
        "the darkened chunk's meshes didn't rebuild their light colors [%.1f] -> [%.1f]",
        zox_tst_bvl_colors_before, zox_tst_bvl_colors_after);
}

// tst: block_vox_light_sampling, the light a minivox takes (get_block_vox_light), no game needed
//  - the brightest of its own voxel and its 6 sides, never a diagonal or further voxel
//  - on a chunk edge, the side past it comes from the neighbor chunk, none = skipped
byte zox_tst_bvl_sampling_ready(ecs* world) {
    (void) world;
    return 1;
}

// a block vox's light from raw lights, no voxels (every voxel passes light)
static inline byte zox_tst_bvl_light(const LightOctree* lights, const LightOctree** neighbor_lights, byte depth, byte3 position) {
    block_vox_lighting l;
    memset(&l, 0, sizeof(l));
    l.lights = lights;
    l.depth = depth;
    for (byte d = 0; d < 6; d++) {
        l.neighbor_lights[d] = neighbor_lights[d];
    }
    return get_block_vox_light(&l, position, zox_light_sky);
}

void zox_tst_bvl_sampling_check(ecs* world) {
    (void) world;
    const byte depth = 3;
    const byte length = octree_size(depth);
    LightOctree chunk;
    create_LightOctree(&chunk);
    chunk.value = darklight;
    LightOctree neighbor;
    create_LightOctree(&neighbor);
    neighbor.value = darklight;
    const LightOctree* none[6] = { 0 };
    const LightOctree* neighbors[6] = { 0 };
    neighbors[direction_right] = &neighbor;
    // dark everywhere
    const byte3 middle = { 4, 4, 4 };
    zox_tst_check(zox_tst_bvl_light(&chunk, none, depth, middle) == darklight, "dark chunk didn't give darklight");
    // one lit side wins, from each direction
    for (byte d = 0; d < 6; d++) {
        int3 side = move_position(byte3_to_int3(middle), d);
        set_LightOctree(&chunk, depth, int3_to_byte3(side), 200);
        const byte light = zox_tst_bvl_light(&chunk, none, depth, middle);
        zox_tst_check(light == 200, "lit side [%i] gave [%i], expected [200]", d, light);
        set_LightOctree(&chunk, depth, int3_to_byte3(side), darklight);
    }
    // a diagonal doesn't count
    set_LightOctree(&chunk, depth, (byte3) { 5, 5, 4 }, 200);
    zox_tst_check(zox_tst_bvl_light(&chunk, none, depth, middle) == darklight, "a diagonal voxel lit the minivox");
    // its own voxel counts, i.e. light passing blocks later
    set_LightOctree(&chunk, depth, middle, 120);
    zox_tst_check(zox_tst_bvl_light(&chunk, none, depth, middle) == 120, "its own voxel's light was ignored");
    // on the +x edge: the neighbor's touching voxel lights it, its far voxel doesn't
    const byte3 edge = { length - 1, 2, 2 };
    set_LightOctree(&neighbor, depth, (byte3) { length - 1, 2, 2 }, 250);
    zox_tst_check(zox_tst_bvl_light(&chunk, neighbors, depth, edge) == darklight, "the neighbor's far voxel lit an edge minivox");
    set_LightOctree(&neighbor, depth, (byte3) { 0, 2, 2 }, 230);
    zox_tst_check(zox_tst_bvl_light(&chunk, neighbors, depth, edge) == 230, "the neighbor's touching voxel didn't light an edge minivox");
    // no neighbor chunk: only its own chunk
    zox_tst_check(zox_tst_bvl_light(&chunk, none, depth, edge) == darklight, "an edge minivox without a neighbor chunk wasn't darklight");
    // brightness is light / 255, like terrain vertex colors
    zox_tst_check(fabsf(block_vox_light_to_brightness(255) - 1.0f) < 0.0001f, "full light isn't brightness 1");
    collapse_LightOctree(&neighbor);
    collapse_LightOctree(&chunk);
}

void zox_tsts_vodes3() {
    zox_tst_add("block_health", zox_tst_block_health_ready, zox_tst_block_health_check, 60);
    zox_tst_set_setup("block_health", zox_tst_level_setup, 0);
    zox_tst_add("block_crack_textured", zox_tst_block_health_ready, zox_tst_block_health_check, 60);
    zox_tst_set_setup("block_crack_textured", zox_tst_block_crack_textured_setup, 0);
    zox_tst_add("block_crack_light", zox_tst_block_crack_light_ready, zox_tst_block_crack_light_check, 60);
    // game flow, failing (doc/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("block_crack_light");
    zox_tst_set_setup("block_crack_light", zox_tst_level_setup, 0);
    zox_tst_add("block_vox_light_sampling", zox_tst_bvl_sampling_ready, zox_tst_bvl_sampling_check, 30);
    zox_tst_add("block_vox_lights", zox_tst_block_vox_lights_ready, zox_tst_block_vox_lights_check, 30);
    zox_tst_set_setup("block_vox_lights", NULL, 1);
}
