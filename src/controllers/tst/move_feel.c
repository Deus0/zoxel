// tst: move_feel, how a player's walking feels in numbers, kept through the movement refactor (doc/plans/movement.md)
//  - one grounded PlayerCharacter with no terrain, player, menus or devices; MoveDirection and Running are driven
//    directly through the same input-to-local mapping, at zoxel's speeds (gam/zoxel/set)
//  - each move from standing, held [zox_tst_mf_hold] seconds then let go: forward, back, right, left and running;
//    crouching is tst crouch
//  - each: its top speed (the flat speed averaged over its last second), how long it took to reach 90% of it, and how
//    far it slid once let go
//  - every frame 1/60s (zox_delta_time_override), time counted in those, seed 666 (tst.sh seeded_tests): the same
//    numbers every run, any machine. At software rendering's ~0.07s frames the old move strafed in pulses (a frame's
//    push near its top speed, held back till friction stopped it)
//  - checks: each near the old move's (zox_tst_mf_feel, 2026-11-27, before the refactor): top speed 5%, time to it
//    0.15s and slide 0.1m, each two frames more (the keys reach the move a frame or two late, longer at 10fps)
//  - the player's speed stat is 1 (the move scales by it, curved: speed_stat_curve)
//  - move_feel_10fps: the same at 0.1s frames, the same numbers (the move is exact at any frame rate)
//  - run: bash bsh/tst.sh move_feel
#define zox_tst_mf_hold 2.5
#define zox_tst_mf_moves 5
const char* zox_tst_mf_names[zox_tst_mf_moves] = { "forward", "back", "right", "left", "run" };
// the old move's feel with zoxel's speeds: top speed m/s, seconds to 90% of it, metres slid stopping
const float3 zox_tst_mf_feel[zox_tst_mf_moves] = {
    { 1.281f, 0.150f, 0.198f },     // forward
    { 1.283f, 0.167f, 0.227f },     // back
    { 1.066f, 0.117f, 0.173f },     // right
    { 1.102f, 0.117f, 0.204f },     // left
    { 2.134f, 0.333f, 0.306f },     // run
};
int zox_tst_mf_move = 0;
double zox_tst_mf_dt = 1.0 / 60.0;    // a frame (move_feel_10fps: 0.1)
float zox_tst_mf_sum[zox_tst_mf_moves], zox_tst_mf_t90[zox_tst_mf_moves], zox_tst_mf_slide[zox_tst_mf_moves];
int zox_tst_mf_samples[zox_tst_mf_moves];
float zox_tst_mf_speeds[1024];  // this move's flat speed each frame, and when
float zox_tst_mf_times[1024];
int zox_tst_mf_count = 0;
entity zox_tst_mf_character = 0;

static inline void zox_tst_mf_drive(ecs* world, int move, byte held) {
    const float2 sticks[4] = { { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 } };
    zox_setv(zox_tst_mf_character, MoveDirection, held ? player3_move_local(sticks[move % 4]) : float3_zero);
    zox_set_tag(zox_tst_mf_character, Running, held && move == 4);
}

static inline float zox_tst_mf_flat_speed(ecs* world, entity character) {
    const float3 v = zox_getv(character, Velocity3D);
    return sqrtf(v.x * v.x + v.z * v.z);
}

byte zox_tst_move_feel_ready(ecs* world) {
    if (!zox_valid(zox_tst_mf_character)) {
        const entity e = zox_new();
        zox_add(e, PlayerCharacter);
        zox_add(e, Frictioned);
        zox_add(e, NoClip);
        zox_set(e, Position3D, { float3_zero });
        zox_set(e, Velocity3D, { float3_zero });
        zox_set(e, Acceleration3D, { float3_zero });
        zox_set(e, Rotation3D, { quaternion_identity });
        zox_set(e, Omega3D, { float3_zero });
        zox_set(e, Alpha3D, { float3_zero });
        zox_set(e, MoveDirection, { float3_zero });
        zox_set(e, FaceDirection, { float3_zero });
        zox_set(e, Grounded, { 1 });
        zox_tst_mf_character = e;
    }
    const double previous_dt = zox_delta_time;
    zox_delta_time = zox_tst_mf_dt;
    zox_delta_time_override_count = 0;
    zox_delta_time_override = 0;
    for (zox_tst_mf_move = 0; zox_tst_mf_move < zox_tst_mf_moves; zox_tst_mf_move++) {
        const int m = zox_tst_mf_move;
        zox_setv(zox_tst_mf_character, Position3D, float3_zero);
        zox_setv(zox_tst_mf_character, Velocity3D, float3_zero);
        zox_setv(zox_tst_mf_character, Acceleration3D, float3_zero);
        zox_tst_mf_count = 0;
        zox_tst_mf_sum[m] = 0;
        zox_tst_mf_samples[m] = 0;
        for (double t = zox_tst_mf_dt; t <= zox_tst_mf_hold + 1e-6; t += zox_tst_mf_dt) {
            zox_tst_mf_drive(world, m, 1);
            zox_run(world, zox_id(character3_move_system));
            zox_run(world, zox_id(friction3_system));
            const float speed = zox_tst_mf_flat_speed(world, zox_tst_mf_character);
            zox_tst_progress(m * 1000 + (int) (t * 10));
            if (zox_tst_mf_count < 1024) {
                zox_tst_mf_speeds[zox_tst_mf_count] = speed;
                zox_tst_mf_times[zox_tst_mf_count++] = t;
            }
            if (t > zox_tst_mf_hold - 1) {
                zox_tst_mf_sum[m] += speed;
                zox_tst_mf_samples[m]++;
            }
        }
        const float top = zox_tst_mf_sum[m] / int_max(1, zox_tst_mf_samples[m]);
        zox_tst_mf_t90[m] = -1;
        for (int i = 0; i < zox_tst_mf_count; i++) {
            if (zox_tst_mf_speeds[i] >= top * 0.9f) {
                zox_tst_mf_t90[m] = zox_tst_mf_times[i];
                break;
            }
        }
        zox_tst_mf_drive(world, m, 0);
        const float3 let_go = zox_getv(zox_tst_mf_character, Position3D);
        float speed = zox_tst_mf_flat_speed(world, zox_tst_mf_character);
        for (double t = zox_tst_mf_dt; speed >= 0.01f && t <= 3; t += zox_tst_mf_dt) {
            zox_run(world, zox_id(character3_move_system));
            zox_run(world, zox_id(friction3_system));
            speed = zox_tst_mf_flat_speed(world, zox_tst_mf_character);
        }
        const float3 p = zox_getv(zox_tst_mf_character, Position3D);
        zox_tst_mf_slide[m] = sqrtf((p.x - let_go.x) * (p.x - let_go.x) + (p.z - let_go.z) * (p.z - let_go.z));
    }
    zox_delta_time = previous_dt;
    return 1;
}

// move_feel at 10 frames a second: the same numbers as at 60 (the move is exact at any frame rate; the old one
//  strafed in pulses at slow frames)
byte zox_tst_move_feel_10fps_ready(ecs* world) {
    zox_tst_mf_dt = 0.1;
    return zox_tst_move_feel_ready(world);
}

void zox_tst_move_feel_check(ecs* world) {
    // a player starts at speed 1 (release once spawned it as a state at mana's base, 4: 2.5x as fast)
    const float stat = character_speed(world, zox_tst_mf_character);
    zox_tst_check(stat == 1, "the player's speed stat [%.2f], not 1", stat);
    // the stat's curve: 1 as is, each point gains less, never past its most
    zox_tst_check(speed_stat_curve(1) == 1 && speed_stat_curve(0.5f) == 0.5f, "speed curve under 1 changed");
    zox_tst_check(fabsf(speed_stat_curve(2) - 1.5f) < 0.001f, "speed stat 2 is [%.3f]x, not 1.5x", speed_stat_curve(2));
    zox_tst_check(speed_stat_curve(3) - speed_stat_curve(2) < speed_stat_curve(2) - speed_stat_curve(1) &&
        speed_stat_curve(100) < 1 + player_speed_bonus_max, "speed curve not diminishing");
    for (int m = 0; m < zox_tst_mf_moves; m++) {
        const float top = zox_tst_mf_sum[m] / int_max(1, zox_tst_mf_samples[m]);
        zox_log("[tst] [metric] move_feel [%s]: top speed [%.3f] m/s, to 90%% in [%.3f]s, slid [%.3f]m stopping",
            zox_tst_mf_names[m], top, zox_tst_mf_t90[m], zox_tst_mf_slide[m]);
        const float3 feel = zox_tst_mf_feel[m];
        if (!feel.x) {
            continue;
        }
        zox_tst_check(fabsf(top - feel.x) <= feel.x * 0.05f, "[%s] top speed [%.3f], was [%.3f]", zox_tst_mf_names[m], top, feel.x);
        // the keys reach the move a frame or two after they're set: two frames more at slow frames
        const float frames = 2 * (float) zox_tst_mf_dt;
        zox_tst_check(fabsf(zox_tst_mf_t90[m] - feel.y) <= 0.15f + frames, "[%s] reached 90%% in [%.3f]s, was [%.3f]s",
            zox_tst_mf_names[m], zox_tst_mf_t90[m], feel.y);
        zox_tst_check(fabsf(zox_tst_mf_slide[m] - feel.z) <= 0.1f + frames * top, "[%s] slid [%.3f]m stopping, was [%.3f]m",
            zox_tst_mf_names[m], zox_tst_mf_slide[m], feel.z);
    }
}

void zox_tsts_move_feel(ecs* world) {
    (void) world;
    zox_tst_add("move_feel", zox_tst_move_feel_ready, zox_tst_move_feel_check, 120);
    zox_tst_set_setup("move_feel", NULL, 1);
    zox_tst_add("move_feel_10fps", zox_tst_move_feel_10fps_ready, zox_tst_move_feel_check, 120);
    zox_tst_set_setup("move_feel_10fps", NULL, 1);
}
