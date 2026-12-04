// tst: swing_motion, placing a block and eating swing the arm as themselves, not a punch (bones/ik/sys/swing.c)
//  - the bare skeleton and camera from punch_motion: no game, realm, player, body meshes or animation-time waits
//  - direct production poses and IK at the place's lift and set-down, and the eat's mouth phase
//  - run: bash bsh/tst.sh swing_motion
float zox_tst_place_guard_up = 0;
float zox_tst_place_lift_up = -1000;
float zox_tst_place_set_up = 1000;
float zox_tst_place_set_out = 0;
byte zox_tst_place_seen = 0;
float zox_tst_eat_guard = 0;
float zox_tst_eat_mouth = 1000;
float zox_tst_eat_mouth_up = 1000;
float zox_tst_eat_mouth_ahead = 0;

static inline float zox_tst_eat_from_head(ecs* world, entity skeleton, entity shoulder) {
    ik_arm arm;
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    if (!zox_valid(head) || !ik_arm_find(world, shoulder, &arm)) {
        return 1000;
    }
    const float3 s = zox_getv(shoulder, Position3D);
    const float3 el = zox_getv(arm.bones[arm.length - 2], Position3D);
    const float3 h = zox_getv(arm.bones[arm.length - 1], Position3D);
    return float3_distance(zox_getv(head, Position3D), h) / (float3_distance(s, el) + float3_distance(el, h));
}

float3 zox_tst_swing_seen;

static byte zox_tst_place_sample(ecs* world, entity skeleton, entity shoulder, float* up, float* out) {
    ik_arm arm;
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    const entity camera = zox_valid(head) ? zox_get_child_by_id(world, head, zox_id(Camera)) : 0;
    if (!zox_valid(camera) || !ik_arm_find(world, shoulder, &arm)) {
        return 0;
    }
    const float3 s = zox_getv(shoulder, Position3D);
    const float3 el = zox_getv(arm.bones[arm.length - 2], Position3D);
    const float3 h = zox_getv(arm.bones[arm.length - 1], Position3D);
    const float4 view_rotation = quaternion_from_axis_angle(float3_up, M_PI);
    const float3 v = float4_rotate_float3(quaternion_inverse(view_rotation),
        float3_sub(h, zox_getv(camera, Position3D)));
    zox_tst_swing_seen = v;
    *up = v.z < -0.001f ? v.y / -v.z : 0;
    *out = float3_distance(s, h) / (float3_distance(s, el) + float3_distance(el, h));
    return 1;
}

static inline void zox_tst_swing_solve(ecs* world, swing_pose pose) {
    const skeleton_now now = skeleton_now_get(world, zox_tst_punch_skeleton);
    const float4 head_rotation = quaternion_from_axis_angle(float3_up, M_PI);
    const float3 look = float4_rotate_float3(head_rotation, float3_backward);
    swing_arm_target(world, &now, zox_tst_punch_shoulder, head_rotation, look, -1, pose,
        zox_getv(zox_tst_punch_camera, Position3D));
    zox_run(world, zox_id(arm_ik_system));
    zox_run(world, zox_id(transform3_children_system));
}

static inline void zox_tst_swing_pose_sample(ecs* world, byte kind, float phase) {
    zox_tst_swing_solve(world, swing_pose_at(&swings[kind], phase, swing_guard));
    float up, out;
    if (!zox_tst_place_sample(world, zox_tst_punch_skeleton, zox_tst_punch_shoulder, &up, &out)) {
        return;
    }
    if (kind == zox_swing_place && phase < 0.3f) {
        zox_tst_place_lift_up = float_max(zox_tst_place_lift_up, up);
    } else if (kind == zox_swing_place) {
        zox_tst_place_set_up = float_min(zox_tst_place_set_up, up);
        zox_tst_place_set_out = float_max(zox_tst_place_set_out, out);
    } else {
        const float from_head = zox_tst_eat_from_head(world, zox_tst_punch_skeleton, zox_tst_punch_shoulder);
        if (from_head < zox_tst_eat_mouth) {
            zox_tst_eat_mouth = from_head;
            zox_tst_eat_mouth_up = up;
            zox_tst_eat_mouth_ahead = -zox_tst_swing_seen.z;
        }

    }
}

byte zox_tst_swing_motion_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_swing_motion_check(ecs* world) {
    zox_tst_punch_spawn(world);
    zox_tst_swing_solve(world, swing_guard);
    float up, out;
    zox_tst_place_seen = zox_tst_place_sample(world, zox_tst_punch_skeleton, zox_tst_punch_shoulder, &up, &out);
    zox_tst_place_guard_up = up;
    zox_tst_eat_guard = zox_tst_eat_from_head(world, zox_tst_punch_skeleton, zox_tst_punch_shoulder);
    zox_tst_swing_pose_sample(world, zox_swing_place, 0.15f);
    zox_tst_swing_pose_sample(world, zox_swing_place, 0.55f);
    for (float phase = 0.45f; phase <= 0.8f; phase += 0.05f) {
        zox_tst_swing_pose_sample(world, zox_swing_eat, phase);
    }
    zox_log("[tst] swing_motion: up (y over ahead) guard [%.3f] lifted [%.3f] set [%.3f], set out [%.3f] of reach",
        zox_tst_place_guard_up, zox_tst_place_lift_up, zox_tst_place_set_up, zox_tst_place_set_out);
    zox_tst_check(zox_tst_place_seen, "no first person camera to see the place from");
    zox_tst_check(zox_tst_place_lift_up > zox_tst_place_guard_up + 0.1f, "the block wasn't lifted above the guard [%f]", zox_tst_place_lift_up);
    zox_tst_check(zox_tst_place_set_up < 0, "the block wasn't set down below the look [%f]", zox_tst_place_set_up);
    zox_tst_check(zox_tst_place_set_out > 0.85f, "the place didn't reach out [%f]", zox_tst_place_set_out);
    zox_log("[tst] swing_motion: the hand from the head (of reach) guard [%.3f] eating [%.3f], up in the view [%.3f] ahead [%.3f]",
        zox_tst_eat_guard, zox_tst_eat_mouth, zox_tst_eat_mouth_up, zox_tst_eat_mouth_ahead);
    zox_tst_check(zox_tst_eat_mouth < zox_tst_eat_guard * 0.7f, "the hand didn't come to the mouth [%f of %f]", zox_tst_eat_mouth, zox_tst_eat_guard);
    zox_tst_check(zox_tst_eat_mouth_up < 0, "eating, the hand isn't under the eyes [%f]", zox_tst_eat_mouth_up);
    zox_tst_check(zox_tst_eat_mouth_ahead > 0, "eating, the hand went through the face [%f]", zox_tst_eat_mouth_ahead);
}

void zox_tsts_swing_motion(ecs* world) {
    zox_tst_add("swing_motion", zox_tst_swing_motion_ready, zox_tst_swing_motion_check, 30);
    zox_tst_set_setup("swing_motion", zox_tst_world_setup, 1);
}
