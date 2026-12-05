// tst: stream_seams_world, the procedural streaming integration soak for stream_seams, kept as a game test
//  - a world of its own, a streamer: checked once it first settles (a game loaded, looking at the distance), then at
//    each step as it walks out and back, a chunk at a time and in jumps, so chunks change lod both ways
//  - each check: every border between two ready chunks, each side's faces read from its meshes (cpu arrays, gpu
//    buffers read back) against what the other side draws (seams.c): no code shared with the meshers, so a wrong rule
//    in them fails here (it replaced stream_sides and stream_gpu_sides, which used the meshers' own rules)
//  - gpu or cpu meshing as the build has it (vulkan: gpu), --gpu_meshing / --cpu_meshing for the other
//  - checks too: no water faces between chunks' water (seen through it), no hidden faces between chunks at one depth
//    (play test 2026-11-28: water faces between chunks; its land, seed 666, has no water on its borders: tst
//    water_border sets water across borders exactly)
//  - run: bash bsh/game_tests/run.sh stream_seams_world [--vulkan] (medium terrain; zox_tst_seed=666 for the same land)
static const int3 zox_tst_seamsw_steps[] = {
    { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { 0, 0, 1 }, { 0, 0, 1 },
    { -3, 0, 0 },   // a jump: chunks change lod by more than one
    { 0, 0, -2 }, { 0, 1, 0 }, { 4, 0, 4 }, { -4, -1, -4 } };
#define zox_tst_seamsw_steps_count ((int) (sizeof(zox_tst_seamsw_steps) / sizeof(zox_tst_seamsw_steps[0])))
byte zox_tst_seamsw_stage = 0;
int zox_tst_seamsw_step = 0;
int zox_tst_seamsw_settled = 0;
int zox_tst_seamsw_frames = 0;
entity zox_tst_seamsw_streamer = 0;
zox_tst_seam_result zox_tst_seamsw_total = { 0 };
int zox_tst_seamsw_bad_steps = 0;

static void zox_tst_seamsw_check_step(ecs* world, entity terrain) {
    zox_tst_seam_reset();
    zox_tst_seam_result step = { 0 };
    zox_tst_seam_check(world, terrain, 0, &step);
    zox_log("[tst] step [%i]: [%i] borders ([%i] between lods), [%i] seams in [%i] of them ([%i] between lods), "
        "[%i] hidden faces drawn ([%i] water, [%i] between lods), [%i] water borders, [%i] beside a chunk not ready "
        "(generating [%i], no materials [%i], a material unbuilt [%i])",
        zox_tst_seamsw_step, step.pairs, step.lod_pairs, step.missing, step.seam_pairs, step.missing_lod, step.extra,
        step.extra_liquid, step.extra_lod, step.liquid_pairs, step.unready,
        step.unready_why[1], step.unready_why[2], step.unready_why[3]);
    zox_tst_seamsw_bad_steps += step.missing > 0;
    zox_tst_seamsw_total.pairs += step.pairs;
    zox_tst_seamsw_total.lod_pairs += step.lod_pairs;
    zox_tst_seamsw_total.missing += step.missing;
    zox_tst_seamsw_total.missing_lod += step.missing_lod;
    zox_tst_seamsw_total.extra += step.extra;
    zox_tst_seamsw_total.extra_liquid += step.extra_liquid;
    zox_tst_seamsw_total.liquid_steps += step.liquid_steps;
    zox_tst_seamsw_total.extra_lod += step.extra_lod;
    zox_tst_seamsw_total.liquid_pairs += step.liquid_pairs;
    zox_tst_seamsw_total.unready += step.unready;
    zox_tst_seamsw_total.unknown += step.unknown;
    zox_tst_seamsw_total.seam_pairs += step.seam_pairs;
    zox_tst_seam_reset();
}

byte zox_tst_stream_seams_world_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    zox_tst_seamsw_frames++;
    if (zox_tst_seamsw_stage == 0) {
        zox_tst_seamsw_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { chunk * 0.5f, chunk, chunk * 0.5f });
        zox_setv(zox_tst_seamsw_streamer, StreamerLevel, 1);
        zox_tst_seamsw_stage = 1;
        return 0;
    }
    // progress is the stream's own (its step, what's still busy), not frames: a stream stuck at a step stalls (fails
    //  fast, saying which) rather than running out its time (ci killed it at 200s, not knowing where)
    static char waiting[128];
    const int busy = zox_tst_terrain_busy(world, terrain);
    snprintf(waiting, sizeof(waiting), "the stream and its meshes to settle, step [%i] of [%i], [%i] busy",
        zox_tst_seamsw_step, zox_tst_seamsw_steps_count, busy);
    zox_tst_waiting = waiting;
    zox_tst_progress(zox_tst_seamsw_step * 100000 + busy * 10 + (zox_tst_seamsw_settled ? 1 : 0));
    zox_tst_seamsw_settled = busy ? 0 : zox_tst_seamsw_settled + 1;
    if (zox_tst_seamsw_frames < 10 || zox_tst_seamsw_settled < 3) {
        return 0;
    }
    zox_tst_seamsw_check_step(world, terrain);
    if (zox_tst_seamsw_step >= zox_tst_seamsw_steps_count) {
        return 1;
    }
    const int3 move = zox_tst_seamsw_steps[zox_tst_seamsw_step];
    float3 position = zox_getv(zox_tst_seamsw_streamer, Position3D);
    position = float3_add(position, (float3) { move.x * chunk, move.y * chunk, move.z * chunk });
    zox_setv(zox_tst_seamsw_streamer, Position3D, position);
    zox_tst_seamsw_step++;
    zox_tst_seamsw_settled = 0;
    zox_tst_seamsw_frames = 0;
    return 0;
}

void zox_tst_stream_seams_world_check(ecs* world) {
    (void) world;
    const zox_tst_seam_result* t = &zox_tst_seamsw_total;
    zox_log("[tst] [metric] stream_seams_world [%s meshing] [%i] borders checked, [%i] between lods: [%i] seams ([%i] between lods) "
        "in [%i] borders over [%i] of [%i] checks, [%i] hidden faces drawn ([%i] water, [%i] between lods), [%i] beside "
        "chunks not ready, [%i] mid upload",
        zox_chunks3_gpu_meshing ? "gpu" : "cpu", t->pairs, t->lod_pairs, t->missing, t->missing_lod, t->seam_pairs,
        zox_tst_seamsw_bad_steps, zox_tst_seamsw_steps_count + 1, t->extra, t->extra_liquid, t->extra_lod, t->unready,
        t->unknown);
    zox_log("[tst] [metric] stream_seams_world [%i] borders with water both sides, [%i] exposed water steps",
        t->liquid_pairs, t->liquid_steps);
    zox_tst_check(zox_tst_seamsw_step >= zox_tst_seamsw_steps_count, "the stream stopped at step [%i]", zox_tst_seamsw_step);
    zox_tst_check(t->pairs > 1000, "only [%i] borders checked", t->pairs);
    zox_tst_check(t->lod_pairs > 100, "only [%i] borders between lods, the lods weren't tested", t->lod_pairs);
    zox_tst_check(!t->missing, "[%i] border cells owed a face and drawn without one (holes), [%i] where lods meet",
        t->missing, t->missing_lod);
    // a settled stream: everything beside a ready chunk is ready, or almost (its edge's last generating)
    zox_tst_check(t->unready * 20 < t->pairs, "[%i] borders beside chunks not ready, of [%i]", t->unready, t->pairs);
    // hidden faces: water's are seen through it; a mixed-lod quad counts as extra_lod only when another of its cells
    // needs it. Fully hidden quads and one-depth internal faces fail; coarse quads needed only on part of their span
    // remain visible artifacts to cover by the mesher's border subdivision, not something this oracle blindly allows.
    zox_tst_check(!t->extra_liquid, "[%i] water faces drawn between chunks' water (seen through it)", t->extra_liquid);
    zox_tst_check(!t->extra, "[%i] hidden solid faces drawn between chunks", t->extra);
}


void zox_tsts_stream_seams_world(ecs* world) {
    (void) world;
    zox_tst_add("stream_seams_world", zox_tst_stream_seams_world_ready, zox_tst_stream_seams_world_check, 240);
    zox_tst_set_setup("stream_seams_world", NULL, 1);
    zox_tst_set_game("stream_seams_world");
}
