// tst: sealed_dark and sealed_dark_top, a room walled in where the sun was goes dark (doc/tech/lighting.md, Dark): no
//  emitter inside, so every voxel in it ends at darklight
//  - an all air chunk in the void (air_chunk.c), fully sunlit, a brick box 7 a side built in one edit, as a player
//    walling and roofing a room in one go
//    - sealed_dark: in the chunk's middle (y 3 to 9)
//    - sealed_dark_top: its roof the chunk's top row (y 9 to 15), the sun's beams come in from the chunk above there
//  - checks: its inside's brightest voxel is darklight; logs its middle column, floor up, and where it's lit if it is
//  - run: bash bsh/tst.sh sealed_dark
byte zox_tst_sdark_stage = 0;
int zox_tst_sdark_settled = 0;
byte zox_tst_sdark_floor = 3;   // the box's floor's y, its roof 6 up

byte zox_tst_sdark_ready(ecs* world, byte floor) {
    const entity chunk = zox_tst_streamed_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (zox_tst_sdark_stage == 0) {
        zox_tst_sdark_floor = floor;
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        for (byte x = 4; x <= 10; x++) for (byte y = floor; y <= floor + 6; y++) for (byte z = 4; z <= 10; z++) {
            if (!(x >= 5 && x <= 9 && y > floor && y < floor + 6 && z >= 5 && z <= 9)) {
                zox_tst_room_set(world, chunk, (byte3) { x, y, z }, bricks, 0);
            }
        }
        zox_tst_sdark_stage = 1;
        return 0;
    }
    zox_tst_waiting = "the box built and its lights settled";
    return zox_tst_room_settled(world, chunk, &zox_tst_sdark_settled);
}

byte zox_tst_sealed_dark_ready(ecs* world) {
    return zox_tst_sdark_ready(world, 3);
}

byte zox_tst_sealed_dark_top_ready(ecs* world) {
    return zox_tst_sdark_ready(world, 9);
}

void zox_tst_sealed_dark_check(ecs* world) {
    const entity chunk = zox_tst_air_found;
    const byte floor = zox_tst_sdark_floor;
    char column[96];
    int n = 0;
    for (byte y = floor; y <= floor + 6; y++) {
        n += snprintf(column + n, sizeof(column) - n, " %i", zox_tst_room_light(world, chunk, (byte3) { 7, y, 7 }));
    }
    int brightest = 0, lit = 0;
    for (byte x = 5; x <= 9; x++) for (byte y = floor + 1; y <= floor + 5; y++) for (byte z = 5; z <= 9; z++) {
        const int light = zox_tst_room_light(world, chunk, (byte3) { x, y, z });
        brightest = light > brightest ? light : brightest;
        lit += light > darklight;
    }
    zox_log("[tst] sealed_dark: its middle column, floor (y %i) to roof [%s ], brightest inside [%i], [%i] of 125 lit",
        floor, column, brightest, lit);
    // where it's lit, a row a z, when it fails
    for (byte y = floor + 1; y <= floor + 5 && brightest > darklight; y++) {
        char row[256];
        int m = 0;
        for (byte z = 5; z <= 9; z++) {
            for (byte x = 5; x <= 9; x++) {
                m += snprintf(row + m, sizeof(row) - m, "%4i", zox_tst_room_light(world, chunk, (byte3) { x, y, z }));
            }
            m += snprintf(row + m, sizeof(row) - m, " |");
        }
        zox_log("[tst] sealed_dark: y [%i] (rows z 5 to 9, x 5 to 9) %s", y, row);
    }
    zox_tst_check(brightest <= darklight, "the sealed room's inside is lit: brightest [%i], [%i] of 125 voxels over darklight [%i]",
        brightest, lit, darklight);
}

// tst: generated_dark, a chunk lit before its voxels were finished is lit again for them at its light stage: light it
//  held from before isn't kept in what's solid now, or in a room they close (lights3 fun/relight.c chunk_lights_clear)
//  - an all air chunk in the void (air_chunk.c), fully sunlit: the light a neighbour floods into a chunk still
//    generating
//  - a brick box 7 a side written straight into its voxels (set_clean_VoxelNode, as a town's walls and homes are made:
//    no edit, nothing darkened), then its light stage (GenerateChunk at zox_generate_terrain_sunlight), as generation's
//  - checks: its walls and its inside end dark (the sky's and blocks' brightest, darklight)
//  - before: the stage only added light, the sunlight stayed in the walls and the closed room, and corners inside
//    homes averaged it in, lit in the day (game test town_light, 2026-11-28)
//  - run: bash bsh/tst.sh generated_dark
byte zox_tst_gdark_stage = 0;
int zox_tst_gdark_settled = 0;
#define zox_tst_gdark_floor 3

static inline byte zox_tst_gdark_wall(byte x, byte y, byte z) {
    const byte f = zox_tst_gdark_floor;
    return !(x >= 5 && x <= 9 && y > f && y < f + 6 && z >= 5 && z <= 9);
}

byte zox_tst_generated_dark_ready(ecs* world) {
    const entity chunk = zox_tst_streamed_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (zox_tst_gdark_stage == 0) {
        zox_tst_waiting = "the air chunk lit";
        if (!zox_tst_room_settled(world, chunk, &zox_tst_gdark_settled)) {
            return 0;
        }
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        const byte depth = zox_getv(chunk, NodeDepth);
        spinlock* lock = zox_octree_lock(world, chunk);
        zox_octree_lock_begin(lock);
        VoxelNode* voxels = zox_getm(chunk, VoxelNode);
        for (byte x = 4; x <= 10; x++) for (byte y = zox_tst_gdark_floor; y <= zox_tst_gdark_floor + 6; y++) for (byte z = 4; z <= 10; z++) {
            if (zox_tst_gdark_wall(x, y, z)) {
                set_clean_VoxelNode(voxels, depth, (byte3) { x, y, z }, bricks);
            }
        }
        zox_octree_lock_end(lock);
        zox_setv(chunk, GenerateChunk, zox_generate_terrain_sunlight);
        zox_tst_gdark_settled = 0;
        zox_tst_gdark_stage = 1;
        return 0;
    }
    zox_tst_waiting = "its light stage done and its lights settled";
    if (zox_has(chunk, GenerateChunk) && zox_getv(chunk, GenerateChunk)) {
        zox_tst_gdark_settled = 0;
        return 0;
    }
    return zox_tst_room_settled(world, chunk, &zox_tst_gdark_settled);
}

void zox_tst_generated_dark_check(ecs* world) {
    const entity chunk = zox_tst_air_found;
    int walls = 0, inside = 0, walls_lit = 0, inside_lit = 0;
    for (byte x = 4; x <= 10; x++) for (byte y = zox_tst_gdark_floor; y <= zox_tst_gdark_floor + 6; y++) for (byte z = 4; z <= 10; z++) {
        const int light = zox_tst_room_light(world, chunk, (byte3) { x, y, z });
        if (zox_tst_gdark_wall(x, y, z)) {
            walls = light > walls ? light : walls;
            walls_lit += light > darklight;
        } else {
            inside = light > inside ? light : inside;
            inside_lit += light > darklight;
        }
    }
    zox_log("[tst] generated_dark: walls brightest [%i] ([%i] lit), inside brightest [%i] ([%i] of 125 lit), darklight [%i]",
        walls, walls_lit, inside, inside_lit, darklight);
    zox_tst_check(walls <= darklight, "its walls hold light from before they were made: brightest [%i], [%i] lit", walls, walls_lit);
    zox_tst_check(inside <= darklight, "its closed room is lit: brightest [%i], [%i] of 125 lit", inside, inside_lit);
}
