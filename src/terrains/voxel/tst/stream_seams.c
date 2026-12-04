// tst: stream_seams, every border between manually spawned chunks is watertight as drawn, where lods meet too
//  - 27 chunks with explicit blocks and voxels; no generated realm, terrain, tunks, height maps or streamer
//  - full detail, mixed lods, multi-depth jumps, overlapping swaps, unload, one settled coarse replacement a frame and refinement
//  - vertical edits open and close a border; two enclosed water cells test liquid faces between chunks
//  - every transition frame and every settled eligible border is checked against the actual meshes by seams.c
//  - stream_seams_world retains procedural stream scheduling and seed coverage as a game test
//  - run: bash bsh/tst.sh stream_seams [--vulkan]
#define zox_tst_ss_stages 11
int zox_tst_ss_stage = 0;
int zox_tst_ss_settled = 0;
byte zox_tst_ss_waiting = 0;
zox_tst_seam_result zox_tst_ss_total = { 0 };
int zox_tst_ss_transition_frames = 0;
int zox_tst_ss_transition_pairs = 0;
int zox_tst_ss_transition_hidden = 0;
int zox_tst_ss_respawn = 0;

static void zox_tst_ss_watch(ecs* world) {
    zox_tst_seam_reset();
    zox_tst_seam_result result = { 0 };
    zox_tst_seam_check(world, zox_tst_sf_parent, 0, &result);
    zox_tst_ss_transition_frames++;
    zox_tst_ss_transition_pairs += result.pairs;
    zox_tst_ss_transition_hidden += result.extra_stable;
    zox_tst_seam_reset();
}

static void zox_tst_ss_liquid(ecs* world) {
    const entity left = zox_tst_sf_chunk((int3) { 0, 0, 0 });
    const entity right = zox_tst_sf_chunk((int3) { 1, 0, 0 });
    const byte3 around_left[5] = { { 14, 6, 6 }, { 15, 5, 6 }, { 15, 7, 6 }, { 15, 6, 5 }, { 15, 6, 7 } };
    const byte3 around_right[5] = { { 1, 6, 6 }, { 0, 5, 6 }, { 0, 7, 6 }, { 0, 6, 5 }, { 0, 6, 7 } };
    for (int i = 0; i < 5; i++) {
        zox_tst_sf_edit(world, left, around_left[i], zox_tst_sf_solid);
        zox_tst_sf_edit(world, right, around_right[i], zox_tst_sf_solid);
    }
    zox_tst_sf_edit(world, left, (byte3) { 15, 6, 6 }, zox_tst_sf_liquid);
    zox_tst_sf_edit(world, right, (byte3) { 0, 6, 6 }, zox_tst_sf_liquid);
}

static void zox_tst_ss_action(ecs* world, int stage) {
    const byte full = terrain_depth;
    if (stage == 1) {
        zox_tst_sf_column_depth(world, -1, full - 1);
        const entity coarse = zox_tst_sf_chunk((int3) { -1, 0, 0 });
        const entity fine = zox_tst_sf_chunk((int3) { 0, 0, 0 });
        for (int y = 0; y < 2; y++) for (int z = 0; z < 2; z++) {
            zox_tst_sf_edit(world, coarse, (byte3) { 15, y, z }, zox_tst_sf_solid);
            zox_tst_sf_edit(world, fine, (byte3) { 0, y, z }, y == 0 && z == 0 ? 0 : zox_tst_sf_solid);
        }
    } else if (stage == 2) {
        zox_tst_sf_row_depth(world, -1, full - 2);
    } else if (stage == 3) {
        zox_tst_sf_layer_depth(world, 1, full - 1);
    } else if (stage == 4) {
        zox_tst_sf_column_depth(world, 0, full);
        zox_tst_sf_column_depth(world, 1, full - 2);
    } else if (stage == 5) {
        zox_tst_sf_unload(world, -1);
    } else if (stage == 6) {
        zox_tst_ss_respawn = 0;
    } else if (stage == 7 || stage == 8) {
        zox_tst_sf_layer_depth(world, 1, full);
        const entity lower = zox_tst_sf_chunk((int3) { 0, 0, 0 });
        const entity upper = zox_tst_sf_chunk((int3) { 0, 1, 0 });
        zox_tst_sf_edit(world, lower, (byte3) { 4, 15, 4 }, zox_tst_sf_solid);
        zox_tst_sf_edit(world, upper, (byte3) { 4, 0, 4 }, stage == 7 ? 0 : zox_tst_sf_solid);
    } else if (stage == 9) {
        zox_tst_sf_column_depth(world, 1, full);
        zox_tst_ss_liquid(world);
    } else if (stage == 10) {
        zox_tst_sf_column_depth(world, -1, full);
        zox_tst_sf_column_depth(world, 0, full);
        zox_tst_sf_column_depth(world, 1, full);
        zox_tst_sf_row_depth(world, -1, full);
        zox_tst_sf_layer_depth(world, 1, full);
    }
}

static void zox_tst_ss_audit(ecs* world, int stage) {
    zox_tst_seam_reset();
    zox_tst_seam_result result = { 0 };
    zox_tst_seam_check(world, zox_tst_sf_parent, 0, &result);
    const int expected = stage == 5 ? 33 : 54;
    zox_log("[tst] stream_seams stage [%i]: [%i] borders, [%i] mixed lod, [%i] missing, [%i] hidden, [%i] liquid",
        stage, result.pairs, result.lod_pairs, result.missing, result.extra, result.liquid_pairs);
    zox_tst_check(result.pairs == expected, "stage [%i] checked [%i] borders, expected [%i]", stage, result.pairs, expected);
    zox_tst_check(!result.unready && !result.unknown, "stage [%i] settled with [%i] unready and [%i] uploading", stage,
        result.unready, result.unknown);
    zox_tst_check(!result.missing, "stage [%i] has [%i] border cells owed a face", stage, result.missing);
    zox_tst_check(!result.extra, "stage [%i] has [%i] hidden solid faces", stage, result.extra);
    zox_tst_check(!result.extra_liquid, "stage [%i] has [%i] liquid faces between liquids", stage, result.extra_liquid);
    if (stage > 0 && stage < 10) {
        zox_tst_check(result.lod_pairs > 0, "stage [%i] checked no mixed lod borders", stage);
    }
    if (stage == 9) {
        zox_tst_check(result.liquid_pairs > 0, "the liquid scenario checked no liquid border");
    }
    zox_tst_ss_total.pairs += result.pairs;
    zox_tst_ss_total.lod_pairs += result.lod_pairs;
    zox_tst_ss_total.missing += result.missing;
    zox_tst_ss_total.extra += result.extra;
    zox_tst_ss_total.extra_liquid += result.extra_liquid;
    zox_tst_ss_total.liquid_pairs += result.liquid_pairs;
    zox_tst_seam_reset();
}

byte zox_tst_stream_seams_ready(ecs* world) {
    zox_test_capture_mesh_border = 1;
    zox_tst_sf_generating(world);
    const entity parent = zox_tst_sf_ready(world);
    if (!parent) {
        zox_tst_waiting = "the manual blocks, tilemap and chunks";
        return 0;
    }
    if (zox_tst_ss_stage >= zox_tst_ss_stages) {
        return 1;
    }
    if (zox_tst_ss_waiting) {
        zox_tst_ss_watch(world);
    }
    if (zox_tst_ss_waiting && zox_tst_ss_stage == 6 && zox_tst_ss_respawn < 9 &&
        !zox_tst_chunks_busy(world, zox_tst_sf_parent))
    {
        const int y = zox_tst_ss_respawn / 3 - 1;
        const int z = zox_tst_ss_respawn % 3 - 1;
        zox_tst_sf_spawn_chunk(world, (int3) { -1, y, z }, terrain_depth - 2);
        zox_tst_ss_respawn++;
        return 0;
    }
    if (!zox_tst_ss_waiting) {
        zox_tst_ss_action(world, zox_tst_ss_stage);
        zox_tst_ss_waiting = 1;
        zox_tst_ss_settled = 0;
        return 0;
    }
    const int busy = zox_tst_chunks_busy(world, parent);
    zox_tst_progress(zox_tst_ss_stage * 1000 + busy * 3 + zox_tst_ss_settled);
    zox_tst_waiting = "the manual chunks to settle";
    zox_tst_ss_settled = busy ? 0 : zox_tst_ss_settled + 1;
    if (zox_tst_ss_settled < 3) {
        return 0;
    }
    zox_tst_ss_audit(world, zox_tst_ss_stage);
    zox_tst_ss_stage++;
    zox_tst_ss_waiting = 0;
    return 0;
}

void zox_tst_stream_seams_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] stream_seams [%i] settled borders checked, [%i] mixed lod", zox_tst_ss_total.pairs,
        zox_tst_ss_total.lod_pairs);
    zox_tst_check(zox_tst_ss_stage == zox_tst_ss_stages, "stopped at stage [%i]", zox_tst_ss_stage);
    zox_tst_check(zox_tst_ss_total.pairs == 573, "checked [%i] total borders, expected 573", zox_tst_ss_total.pairs);
    zox_tst_check(zox_tst_ss_total.lod_pairs > 0, "no mixed lod borders checked");
    zox_tst_check(zox_tst_ss_total.liquid_pairs > 0, "no liquid borders checked");
    zox_tst_check(!zox_tst_ss_total.missing, "[%i] total missing border faces", zox_tst_ss_total.missing);
    zox_tst_check(!zox_tst_ss_total.extra_liquid, "[%i] total hidden liquid faces", zox_tst_ss_total.extra_liquid);
    zox_log("[tst] [metric] stream_seams transitions: [%i] frames, [%i] borders, [%i] stable hidden faces",
        zox_tst_ss_transition_frames, zox_tst_ss_transition_pairs, zox_tst_ss_transition_hidden);
    zox_tst_check(zox_tst_ss_transition_pairs > 0, "no transition borders checked");
    zox_tst_check(!zox_tst_ss_transition_hidden, "[%i] stable hidden faces during manual LOD transitions",
        zox_tst_ss_transition_hidden);
}

extern byte zox_chunks3_atomic_transitions;

void zox_tst_stream_seams_atomic_setup() {
    zox_tst_world_setup();
    zox_chunks3_atomic_transitions = 1;
}

void zox_tsts_stream_seams(ecs* world) {
    zox_tst_add("stream_seams", zox_tst_stream_seams_ready, zox_tst_stream_seams_check, 90);
    zox_tst_set_setup("stream_seams", zox_tst_world_setup, 1);
    zox_tst_add("stream_seams_atomic", zox_tst_stream_seams_ready, zox_tst_stream_seams_check, 90);
    zox_tst_set_setup("stream_seams_atomic", zox_tst_stream_seams_atomic_setup, 1);
}
