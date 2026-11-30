// tst: punch_motion, a bare skeleton's punch bends its arm and keeps the guard out of the view's middle
//  - an owner, skeleton, head, right arm and first person camera; no game, realm, body meshes or player
//  - the guard's elbow is bent and its hand is visible to the side; the pulled back elbow bends more
//  - at the held hit the hand reaches out and its palm faces down
//  - production pose, IK and hierarchy functions run directly on each pose, without animation time or game frames
//  - run: bash bsh/tst.sh punch_motion
entity zox_tst_punch_owner = 0;
entity zox_tst_punch_skeleton = 0;
entity zox_tst_punch_head = 0;
entity zox_tst_punch_shoulder = 0;
entity zox_tst_punch_camera = 0;

static entity zox_tst_punch_bone(ecs* world, entity parent, float3 position, float3 local) {
    return spawn_body_bone(world, prefab_bone, zox_tst_punch_skeleton, parent, position, local, float3_zero);
}

static void zox_tst_punch_spawn(ecs* world) {
    zox_tst_punch_owner = zox_new();
    zox_setv(zox_tst_punch_owner, Position3D, float3_zero);
    zox_setv(zox_tst_punch_owner, Rotation3D, quaternion_identity);
    zox_tst_punch_skeleton = spawn_skeleton(world, zox_tst_punch_owner);
    zox_tst_punch_head = zox_tst_punch_bone(world, zox_tst_punch_skeleton, (float3) { 0, 0.5f, 0 },
        (float3) { 0, 0.5f, 0 });
    zox_add(zox_tst_punch_head, HeadBone);
    zox_set_link(world, zox_tst_punch_skeleton, HeadBoneLink, zox_tst_punch_head);
    zox_tst_punch_camera = zox_new();
    zox_add(zox_tst_punch_camera, Camera);
    zox_setv(zox_tst_punch_camera, Position3D, float3_zero);
    zox_setv(zox_tst_punch_camera, Rotation3D, quaternion_identity);
    zox_setv(zox_tst_punch_camera, LocalPosition3D, ((float3) { 0, 0.05f, -0.03f }));
    zox_setv(zox_tst_punch_camera, LocalRotation3D, quaternion_identity);
    zox_set_parent_non_fragment(world, zox_tst_punch_camera, zox_tst_punch_head);
    zox_tst_punch_shoulder = zox_tst_punch_bone(world, zox_tst_punch_skeleton, (float3) { -0.18f, 0.42f, 0 },
        (float3) { -0.18f, 0.42f, 0 });
    zox_add(zox_tst_punch_shoulder, ShoulderBone);
    zox_setv(zox_tst_punch_shoulder, IKTarget, float3_zero);
    zox_setv(zox_tst_punch_shoulder, IKWeight, 1);
    zox_set_link(world, zox_tst_punch_skeleton, ShoulderBoneLink, zox_tst_punch_shoulder);
    const entity elbow = zox_tst_punch_bone(world, zox_tst_punch_shoulder, (float3) { -0.18f, 0.26f, 0 },
        (float3) { 0, -0.16f, 0 });
    zox_add(elbow, ArmBone);
    const entity hand = zox_tst_punch_bone(world, elbow, (float3) { -0.18f, 0.10f, 0 },
        (float3) { 0, -0.16f, 0 });
    zox_add(hand, HandBone);
    zox_set_link(world, zox_tst_punch_skeleton, HandBoneLink, hand);
    zox_run(world, zox_id(transform3_children_system));
}

static void zox_tst_punch_solve(ecs* world, swing_pose pose) {
    const skeleton_now now = skeleton_now_get(world, zox_tst_punch_skeleton);
    const float4 head_rotation = quaternion_rotate(zox_getv(zox_tst_punch_head, Rotation3D),
        zox_getv(zox_tst_punch_camera, LocalRotation3D));
    const float3 look = float4_rotate_float3(head_rotation, float3_backward);
    swing_arm_target(world, &now, zox_tst_punch_shoulder, head_rotation, look, -1, pose,
        zox_getv(zox_tst_punch_camera, Position3D));
    zox_run(world, zox_id(arm_ik_system));
    zox_run(world, zox_id(transform3_children_system));
}

static float zox_tst_punch_sample(ecs* world, float* bend, float3* seen) {
    ik_arm arm;
    if (!ik_arm_find(world, zox_tst_punch_shoulder, &arm)) {
        return 0;
    }
    const entity elbow = arm.bones[arm.length - 2];
    const entity hand = arm.bones[arm.length - 1];
    const float3 s = zox_getv(zox_tst_punch_shoulder, Position3D);
    const float3 el = zox_getv(elbow, Position3D);
    const float3 h = zox_getv(hand, Position3D);
    *bend = fabsf(zox_getv(elbow, LocalRotation3D).w);
    *seen = float4_rotate_float3(quaternion_inverse(zox_getv(zox_tst_punch_camera, Rotation3D)),
        float3_sub(h, zox_getv(zox_tst_punch_camera, Position3D)));
    return float3_distance(s, h) / (float3_distance(s, el) + float3_distance(el, h));
}

byte zox_tst_punch_motion_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_punch_motion_check(ecs* world) {
    zox_tst_punch_spawn(world);
    float guard_bend, pull_bend, bend;
    float3 guard_seen, seen;
    zox_tst_punch_solve(world, swing_guard);
    zox_tst_punch_sample(world, &guard_bend, &guard_seen);
    zox_tst_punch_solve(world, swing_pose_at(&swings[zox_swing_punch], 0.2f, swing_guard));
    zox_tst_punch_sample(world, &pull_bend, &seen);
    zox_tst_punch_solve(world, swing_pose_at(&swings[zox_swing_punch], 0.55f, swing_guard));
    const float strike_out = zox_tst_punch_sample(world, &bend, &seen);
    ik_arm arm;
    float3 palm = float3_zero;
    if (ik_arm_find(world, zox_tst_punch_shoulder, &arm)) {
        const entity hand = arm.bones[arm.length - 1];
        palm = float4_rotate_float3(quaternion_rotate(quaternion_inverse(zox_getv(zox_tst_punch_owner, Rotation3D)),
            zox_getv(hand, Rotation3D)), float3_forward);
    }
    zox_log("[tst] punch_motion: guard elbow w [%.3f], pulled back w [%.3f], strike out [%.3f] of reach",
        guard_bend, pull_bend, strike_out);
    zox_log("[tst] punch_motion: the guard's hand in the camera [%.3f %.3f %.3f]", guard_seen.x, guard_seen.y, guard_seen.z);
    zox_log("[tst] punch_motion: the palm at the hit [%.2f %.2f %.2f]", palm.x, palm.y, palm.z);
    zox_tst_check(guard_bend < 0.98f, "the guard's elbow is locked straight [%f]", guard_bend);
    zox_tst_check(pull_bend < guard_bend - 0.05f, "pulled back, the elbow bent no more than the guard [%f]", pull_bend);
    zox_tst_check(guard_seen.z < 0 && fabsf(guard_seen.x) < -guard_seen.z * 1.33f && fabsf(guard_seen.y) < -guard_seen.z,
        "the guard's hand is out of the first person view [%.3f %.3f %.3f]", guard_seen.x, guard_seen.y, guard_seen.z);
    zox_tst_check(fabsf(guard_seen.x) > -guard_seen.z * 0.9f,
        "the guard's hand is in the view's middle [%.3f %.3f %.3f]", guard_seen.x, guard_seen.y, guard_seen.z);
    zox_tst_check(strike_out > 0.85f, "the strike didn't reach out [%f]", strike_out);
    zox_tst_check(palm.y < -0.8f, "at the hit the fist's palm isn't down [%.2f %.2f %.2f]", palm.x, palm.y, palm.z);
}

void zox_tsts_punch_motion(ecs* world) {
    zox_tst_add("punch_motion", zox_tst_punch_motion_ready, zox_tst_punch_motion_check, 30);
    zox_tst_set_setup("punch_motion", zox_tst_world_setup, 1);
}
