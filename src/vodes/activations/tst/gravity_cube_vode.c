// tst: gravity_cube_vode, a gravity cube's block vox plays its off and on animations (vode_animate_system)
//  - one gravity cube in the no-player air-chunk fixture, no game or character needed for block voxes to spawn
//  - its block's ModelLink (off) and ActiveModelLink (on) are two VoxAnimations
//  - its block vox spawns ModelAnimated and shows at least two off frames and none of the on animation; block_use then
//    selects an active on frame within half a second
//  - run: bash bsh/tst.sh gravity_cube_vode
byte zox_tst_gcv_stage = 0;
double zox_tst_gcv_time = 0, zox_tst_gcv_seen = 0, zox_tst_gcv_on_delay = 99;
int3 zox_tst_gcv_cube;
int zox_tst_gcv_off_frames = 0, zox_tst_gcv_off_wrong = 0;
byte zox_tst_gcv_animated = 0, zox_tst_gcv_on_seen = 0, zox_tst_gcv_animations = 0;

static inline int zox_tst_gcv_frame_count() {
    int count = 0;
    for (int f = 0; f < 16; f++) {
        count += (zox_tst_gcv_off_frames >> f) & 1;
    }
    return count;
}

byte zox_tst_gravity_cube_vode_ready(ecs* world) {
    const entity chunk = zox_tst_streamed_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    const entity terrain = zox_tst_world_terrain;
    const entity realm = zox_tst_world_realm;
    const double t = zox_current_time - zox_tst_gcv_time;
    if (zox_tst_gcv_stage == 0) {
        const int length = octree_size(zox_getv(terrain, NodeDepth));
        const int3 c = zox_getv(chunk, ChunkPosition);
        zox_tst_gcv_cube = (int3) { c.x * length + 8, c.y * length + 6, c.z * length + 8 };
        const byte cube = zox_getv(zox_tst_air_block(world, zox_id(BlockGravity)), BlockIndex);
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = cube, .position = { 8, 6, 8 } });
        zox_tst_gcv_stage = 1;
        zox_tst_gcv_time = zox_current_time;
        return 0;
    }
    const entity kind = zox_tst_air_block(world, zox_id(BlockGravity));
    const entity off = zox_get_link(world, kind, ModelLink), on = zox_get_link(world, kind, ActiveModelLink);
    zox_tst_gcv_animations = zox_valid(off) && zox_has(off, VoxAnimation) && zox_valid(on) && zox_has(on, VoxAnimation) && off != on;
    const entity vode = terrain_vode_at(world, terrain, zox_tst_gcv_cube);
    const entity frame = zox_valid(vode) ? zox_get_link(world, vode, ModelLink) : 0;
    zox_tst_progress(zox_tst_gcv_stage * 100000 + zox_tst_gcv_off_frames * 100 + (zox_valid(vode) ? 10 : 0) +
        (zox_valid(frame) ? zox_getv(frame, ModelFrame) : 0));
    if (zox_tst_gcv_stage == 1) {
        static char waiting[256];
        snprintf(waiting, sizeof(waiting), "the cube's block vox to play its off frames (voxel [%i] vox [%i] frame [%i] chunk update [%i] vodes spawned [%i])",
            terrain_voxel_at(world, terrain, zox_tst_gcv_cube), zox_valid(vode), zox_valid(frame),
            zox_has(chunk, ChunkUpdate), zox_has(chunk, BlocksSpawned));
        zox_tst_waiting = waiting;
        if (!zox_valid(frame) || !zox_has(frame, ModelFrame)) {
            return t > 15;
        }
        zox_tst_gcv_animated = zox_has(vode, ModelAnimated);
        zox_tst_gcv_off_wrong += zox_get_parent(world, frame) != off;
        const byte index = zox_getv(frame, ModelFrame);
        if (index < 16) {
            zox_tst_gcv_off_frames |= 1 << index;
        }
        if (!zox_tst_gcv_seen) {
            zox_tst_gcv_seen = zox_current_time;
        }
        if (zox_tst_gcv_frame_count() < 2 && zox_current_time - zox_tst_gcv_seen < 5) {
            return 0;
        }
        block_use(world, 0, terrain, realm, zox_tst_gcv_cube);
        zox_tst_gcv_stage = 2;
        zox_tst_gcv_time = zox_current_time;
        return 0;
    }
    zox_tst_waiting = "the cube's active on frame";
    if (zox_valid(frame) && zox_get_parent(world, frame) == on && zox_has(frame, ModelActive)) {
        zox_tst_gcv_on_seen = 1;
        zox_tst_gcv_on_delay = t;
        return 1;
    }
    return t > 3;
}

void zox_tst_gravity_cube_vode_check(ecs* world) {
    (void) world;
    const int frames_seen = zox_tst_gcv_frame_count();
    zox_log("[tst] gravity_cube_vode: [%i] off frames, wrong animation [%i], on seen [%i] after [%.3fs]",
        frames_seen, zox_tst_gcv_off_wrong, zox_tst_gcv_on_seen, zox_tst_gcv_on_delay);
    zox_tst_check(zox_tst_gcv_stage == 2, "the test stopped at stage [%i] (no block vox?)", zox_tst_gcv_stage);
    zox_tst_check(zox_tst_gcv_animations, "its block's ModelLink and ActiveModelLink aren't two VoxAnimations");
    zox_tst_check(zox_tst_gcv_animated, "its block vox isn't ModelAnimated");
    zox_tst_check(frames_seen >= 2, "its block vox showed [%i] frames while off, it isn't animated", frames_seen);
    zox_tst_check(!zox_tst_gcv_off_wrong, "its block vox showed another animation's frame [%i] times while off", zox_tst_gcv_off_wrong);
    zox_tst_check(zox_tst_gcv_on_seen, "its block vox didn't show its on animation's frames once on");
    zox_tst_check(zox_tst_gcv_on_delay <= 0.5f, "its on frame took [%.3fs], over half a second", zox_tst_gcv_on_delay);
}
