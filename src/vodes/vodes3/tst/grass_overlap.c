// tst: grass_overlap, no two render-enabled vox instances (grass, flowers) in one 1/64m cell: overlapping copies were
//  seen, one at another LOD over the other. The shared detector and its deliberate-copy antithesis are proven quickly
//  by vox_instance_overlap (rendering3/tst/overlap.c); this test supplies the real streaming and LOD lifecycle.
//  - sample standing until 30 visible frames and three quiet frames; move 24 blocks, require real LOD/visible-set
//    activity, then take 30 more samples and three quiet frames (120 samples a stage caps a broken run)
//  - logs up to four pairs' names, parents, render depths, disabled states and linked LOD meshes
//  - a world of its own, a streaming camera, no player, npcs or game ui
//  - run: bash bsh/tst.sh grass_overlap (and with zox_tst_settings=<your settings.cfg> for Block Res 5)
#define zox_tst_overlap_max 65536
#define zox_tst_overlap_stage_samples 30
#define zox_tst_overlap_stage_cap 120
zox_tst_overlap_spot zox_tst_overlap_spots[zox_tst_overlap_max];
int zox_tst_overlap_count = 0;
int zox_tst_overlap_copies = 0;     // most copies seen in a frame
int zox_tst_overlap_frames = 0;     // frames sampled
int zox_tst_overlap_most = 0;       // most instances seen in a frame
byte zox_tst_overlap_logged = 0;
byte zox_tst_overlap_sampling = 0;
byte zox_tst_overlap_stage = 0;
int zox_tst_overlap_stage_frames = 0;
int zox_tst_overlap_previous = -1;
int zox_tst_overlap_quiet = 0;
byte zox_tst_overlap_frame_activity = 0;
byte zox_tst_overlap_changed = 0;
byte zox_tst_overlap_moved = 0;
int3 zox_tst_overlap_stream_start = { 0 };
entity zox_tst_overlap_camera = 0;

static inline void zox_tst_overlap_log(ecs* world, entity e) {
    if (!zox_alive(e)) {
        zox_log("[tst]   [%lu] deleted before its overlap was logged", e);
        return;
    }
    const entity parent = zox_get_parent(world, e);
    const entity instance = zox_get_link(world, e, InstanceLink);
    const char* name = zox_getn(e);
    const char* parent_name = zox_alive(parent) ? zox_getn(parent) : NULL;
    const char* instance_name = zox_alive(instance) ? zox_getn(instance) : NULL;
    zox_log("[tst]   [%s] %lu parent [%s] %lu render depth [%i] disabled [%i] mesh [%s] %lu",
        name ? name : "unnamed", e, parent_name ? parent_name : "none", parent,
        zox_has(e, RenderDepth) ? zox_getv(e, RenderDepth) : -1,
        zox_has(e, RenderDisabled) ? zox_getv(e, RenderDisabled) : -1,
        instance_name ? instance_name : "none", instance);
}

void tst_grass_overlap_system(iter* it) {
    zox_sys_on_begin();
    if (!zox_tst_overlap_sampling) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDisabled);
    zox_sys_in(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_tst_overlap_frame_activity |= zox_has(e, RenderDepthDirty) &&
            zox_getv(e, RenderDepthDirty) == zox_dirty_active;
        zox_sys_i(RenderDisabled, disabled);
        zox_sys_i(Position3D, position);
        if (disabled->value || !zox_valid(zox_get_link(world, e, InstanceLink)) || zox_tst_overlap_count >= zox_tst_overlap_max) {
            continue;
        }
        const float3 p = position->value;
        zox_tst_overlap_spots[zox_tst_overlap_count++] = (zox_tst_overlap_spot) {
            .at = zox_tst_overlap_position(p), .e = e };
    }
    zox_sys_on_end();
} zoxd_system(tst_grass_overlap_system);

// after the probe ran this frame: the copies among the places gathered
static inline void zox_tst_overlap_count_copies(ecs* world) {
    int2 pairs[4];
    const int copies = zox_tst_overlap_pairs(zox_tst_overlap_spots, zox_tst_overlap_count, pairs, 4);
    for (int i = 0; i < copies && zox_tst_overlap_logged < 4; i++) {
        zox_tst_overlap_logged++;
        const int3 a = zox_tst_overlap_spots[pairs[i].x].at;
        zox_log("[tst] grass_overlap: a copy at [%.2f %.2f %.2f]", a.x / 64.0f, a.y / 64.0f, a.z / 64.0f);
        zox_tst_overlap_log(world, zox_tst_overlap_spots[pairs[i].x].e);
        zox_tst_overlap_log(world, zox_tst_overlap_spots[pairs[i].y].e);
    }
    zox_tst_overlap_copies = copies > zox_tst_overlap_copies ? copies : zox_tst_overlap_copies;
    zox_tst_overlap_most = zox_tst_overlap_count > zox_tst_overlap_most ? zox_tst_overlap_count : zox_tst_overlap_most;
    const byte activity = zox_tst_overlap_frame_activity ||
        (zox_tst_overlap_previous >= 0 && zox_tst_overlap_previous != zox_tst_overlap_count);
    zox_tst_overlap_frame_activity = 0;
    zox_tst_overlap_changed |= zox_tst_overlap_stage == 1 && activity;
    zox_tst_overlap_quiet = activity ? 0 : zox_tst_overlap_quiet + 1;
    zox_tst_overlap_previous = zox_tst_overlap_count;
    zox_tst_overlap_frames++;
    zox_tst_overlap_stage_frames++;
    zox_tst_overlap_count = 0;
}

byte zox_tst_grass_overlap_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    if (!zox_tst_overlap_camera) {
        const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
        const float3 eye = { 0, chunk * 3, -chunk * 2 };
        const float3 target = { 0, -chunk, chunk * 3 };
        zox_tst_overlap_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 70,
            viewport_grid_cell(0, 1, 1));
        prefab_add_streamer(world, zox_tst_overlap_camera);
        zox_set_link(world, zox_tst_overlap_camera, StreamLink, terrain);
        zox_setv(zox_tst_overlap_camera, StreamerLevel, 1);
        return 0;
    }
    zox_tst_overlap_count_copies(world);
    if (zox_tst_overlap_stage == 1) {
        zox_tst_overlap_moved |= !int3_equals(zox_getv(zox_tst_overlap_camera, StreamPosition), zox_tst_overlap_stream_start);
    }
    zox_tst_progress(zox_tst_overlap_stage * 1000 + zox_tst_overlap_frames);
    if (!zox_tst_overlap_sampling) {
        zox_tst_overlap_sampling = 1;
    }
    if (zox_tst_overlap_stage == 0) {
        zox_tst_waiting = "30 settled samples standing";
        if (!zox_tst_overlap_most || zox_tst_overlap_stage_frames < zox_tst_overlap_stage_samples ||
            zox_tst_overlap_quiet < 3) {
            return 0;
        }
        // move 24 blocks: lods change round the camera
        zox_tst_overlap_stream_start = zox_getv(zox_tst_overlap_camera, StreamPosition);
        const float scale = zox_getv(terrain, BlockScale);
        float3 p = zox_getv(zox_tst_overlap_camera, Position3D);
        p.x += 24 * scale;
        zox_setv(zox_tst_overlap_camera, Position3D, p);
        zox_tst_overlap_stage = 1;
        zox_tst_overlap_stage_frames = 0;
        zox_tst_overlap_previous = -1;
        zox_tst_overlap_quiet = 0;
        return 0;
    }
    zox_tst_waiting = "LOD activity, then 30 settled samples after moving";
    return (zox_tst_overlap_changed && zox_tst_overlap_stage_frames >= zox_tst_overlap_stage_samples &&
        zox_tst_overlap_quiet >= 3) || zox_tst_overlap_stage_frames >= zox_tst_overlap_stage_cap;
}

void zox_tst_grass_overlap_check(ecs* world) {
    (void) world;
    zox_tst_overlap_sampling = 0;
    zox_log("[tst] [metric] grass_overlap [%i] frames, up to [%i] visible instances, up to [%i] copies in a frame, LOD activity [%i]",
        zox_tst_overlap_frames, zox_tst_overlap_most, zox_tst_overlap_copies, zox_tst_overlap_changed);
    zox_tst_check(zox_tst_overlap_most, "no visible vox instances seen");
    zox_tst_check(zox_tst_overlap_changed, "no LOD or visible-instance activity followed the 24-block move");
    zox_tst_check(zox_tst_overlap_moved, "the camera's stream position never followed the 24-block move");
    zox_tst_check(!zox_tst_overlap_copies, "[%i] vox instances drawn over another at the same place", zox_tst_overlap_copies);
}

void zox_tst_grass_overlap_setup(void) {
    zox_tst_world_setup();
    disable_npcs = 1;
}

void zox_tsts_grass_overlap(ecs* world) {
    zox_tst_add("grass_overlap", zox_tst_grass_overlap_ready, zox_tst_grass_overlap_check, 90);
    zox_tst_set_setup("grass_overlap", zox_tst_grass_overlap_setup, 1);
    zox_system_1(
        tst_grass_overlap_system,
        zoxp_render,
        [in] rendering.RenderDisabled,
        [in] transforms3.Position3D,
        [none] rendering.RendererInstance
    );
}
