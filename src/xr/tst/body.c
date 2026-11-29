// tst: xr_body, in a game on the simulator the player's character is the body (fun/body.c)
//  - into a game as xr_play does, then: the head turned (the headset), the left stick held, walked in the room
//  - the head turn: the character's facing stays, its head bone turns, the camera (on it) looks where the head does
//  - the eyes ride the character: the view's eyes (the body, then the head) are at the camera every frame, and the
//    roam never takes the camera up (it did each frame, folding the head's turn into the body)
//  - walking in the room at a wall: the body stops at it (physics, collisions), not through
//  - the hands on their controllers: walking, a hand stays where it is on the body as standing (it trailed a frame)
//  - everything tracked is scaled to the body (its height over the player's): leaning 0.3m in the room moves the
//    eyes 0.3m scaled
//  - the left stick (doc/tech/vr.md): the view (the eyes) at speed straight away and stopped straight away, each
//    frame's move steady over its dt (a view speeding up or sliding sickens); the body walks after it by the move
//    (physics), back under the view half a second after it stops (the view's lead on it under 3cm: it slides ~10cm
//    past, then steps back)
//  - the device mode is the controllers': they're enabled playing, the keyboard, mouse and touchscreen feeders
//    (on a headset Android's stray pointer events switched the mode off them, the stick didn't walk)
//  - looking about (the simulator's head turning about a neck, as a person's) doesn't move the body
//  - leaning 0.3m in the room: the eyes go 0.3m (scaled), the upper body leaning (the head bone with them), the body
//    hardly moving (it slid the upright body, the eyes sank into the chest bending)
//  - its later phases are xr_lean's (tst/lean.c): crouching, turning round, leaning at 72 fps, bending, recentring
//  - the body's feet are planted (PlantFeet): looking about they stay where they are in the world
//  - run: bash bsh/tst.sh xr_body
int zox_tst_xr_body_frames = 0;
int zox_tst_xr_body_end = 440;           // xr_body's phases end here, xr_lean's (tst/lean.c) go on after
float zox_tst_xr_body_worst_eyes = 0;       // the view's eyes from the camera, worst
float zox_tst_xr_body_facing_turn = 0;      // the character's facing, turned by the head (should stay)
float zox_tst_xr_body_look = 0;             // the camera's look on the head's (1 the same)
float zox_tst_xr_body_walked = 0;           // by the stick
float zox_tst_xr_body_room = 0;             // by the room
float zox_tst_xr_body_started = 0;          // the view's speed 3 frames into the stick (no inertia: at speed)
float zox_tst_xr_body_lead_after = 1;       // the view's lead on the body half a second after the stick's let go
float zox_tst_xr_body_lead_most = 0;        // the most the view led the body walking
float3 zox_tst_xr_body_eyes_last;
float zox_tst_xr_body_stopped = 1;          // 3 frames after it's let go (stopped)
float zox_tst_xr_body_speed_min = 1000;     // each frame's move over its dt, walking: steady (no bumps)
float zox_tst_xr_body_speed_max = 0;
float zox_tst_xr_body_dt_last = 0;          // read at zoxp_dbg_end it's the next frame's dt: the last one's is this frame's
float3 zox_tst_xr_body_last;
float3 zox_tst_xr_body_hand_still;          // the right hand in the body's space, standing
byte zox_tst_xr_body_hand_seen = 0;
float zox_tst_xr_body_hand_walking = -1;    // walking, its worst shift from standing (a frame behind, the walk's step)
float zox_tst_xr_body_wall_moved = -1;      // walked 2m in the room at a wall 1m away: how far it got
byte zox_tst_xr_body_wall_built = 0;
float3 zox_tst_xr_body_wall_dir;
float4 zox_tst_xr_body_facing;
float3 zox_tst_xr_body_from;
float3 zox_tst_xr_body_look_from;
float zox_tst_xr_body_look_drift = -1;      // the body moved, looking about
float zox_tst_xr_body_crouch = 0;           // the view's eyes lowered, crouched
float zox_tst_xr_body_crouch_knee = 1;      // a calf's w crouched (bent: under 1)
float zox_tst_xr_body_crouch_drop = 0;      // the hips' drop crouched
float3 zox_tst_xr_body_eyes_from;
float3 zox_tst_xr_body_head_from;
float zox_tst_xr_body_lean_eyes = 0;        // the eyes moved leaning 0.3m
float zox_tst_xr_body_lean_head = 0;        // the head bone moved leaning
float zox_tst_xr_body_bend_back = 0;        // bending down: the hips back (the body's space, +z ahead)
float zox_tst_xr_body_bend_pitch = 0;       // the spine's lean, radians
float zox_tst_xr_body_bend_moved = -1;      // the body moved
float zox_tst_xr_body_bend_eyes = -1;       // the eyes from where the player's are
float zox_tst_xr_body_bend_view_off = -1;   // the view off the body's neck
float4 zox_tst_xr_body_recentre_room;
float zox_tst_xr_body_recentre_room_moved = -1;     // the view's turn as it recentred (0 still)
float zox_tst_xr_body_recentre_turn = -1;           // the room's turn on the body after (0 straight)
float4 zox_tst_xr_body_turn_room;           // the room on the world before turning round
float zox_tst_xr_body_turned = 0;           // the body's turn after the head turned round (radians)
float zox_tst_xr_body_turn_room_moved = 1;  // the room's turn on the world as the body turned (radians, 0 still)
float zox_tst_xr_body_far_moved = -1;       // leaning 0.8m at a headset's frame rate: the body moved

static inline float3 zox_tst_xr_body_eyes() {
    return float4x4_get_position(float4x4_multiply(
        float4x4_transform(float3_scale(xr_head_now_position, xr_view_scale), xr_head_now_rotation), xr_view_body));
}

static inline float zox_tst_xr_body_across(float3 a, float3 b) {
    return sqrtf((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}
float zox_tst_xr_body_crouch_drift = -1;
float3 zox_tst_xr_body_feet[2];
float zox_tst_xr_body_feet_moved = -1;      // the planted feet moved in the world, looking about
byte zox_tst_xr_body_feet_planting = 0;

// the body's two feet in the world, 0 without two legs
static byte zox_tst_xr_body_feet_get(ecs* world, entity character, float3* feet) {
    const entity skeleton = get_skeleton(world, character);
    const BoneLinks* bones = zox_valid(skeleton) ? zox_get(skeleton, BoneLinks) : NULL;
    byte count = 0;
    ik_leg leg;
    for (int i = 0; bones && i < bones->length && count < 2; i++) {
        if (zox_valid(bones->value[i]) && zox_has(bones->value[i], ThighBone) && ik_leg_find(world, bones->value[i], &leg)) {
            feet[count++] = zox_getv(leg.foot, Position3D);
        }
    }
    return count == 2;
}

byte zox_tst_xr_body_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_body_frames;
    zox_tst_progress(f);
    zox_tst_waiting = "the head, stick and room";
    if (f > 60) {
        // the eyes in the view at the camera: the view's body, the head's centre on top (the sim's eyes straddle it)
        const float3 eyes = float4x4_get_position(float4x4_multiply(
            float4x4_transform(float3_scale(xr_head_now_position, xr_view_scale), xr_head_now_rotation), xr_view_body));
        const float d = float3_distance(eyes, zox_getv(xr_camera, Position3D));
        // the stick and room steps move it a frame ahead of the hierarchy, so only while still
        if ((f < 130) && d > zox_tst_xr_body_worst_eyes) {
            zox_tst_xr_body_worst_eyes = d;
        }
    }
    {
        const entity shoulder = xr_hands_shoulder(world, get_skeleton(world, character), xr_hand_right);
        ik_arm arm;
        xr_body_frame frame;
        if (zox_valid(shoulder) && zox_has(shoulder, IKHeld) && ik_arm_find(world, shoulder, &arm) &&
            xr_body_frame_get(world, xr_camera, xr_head_now_rotation, xr_head_now_position, &frame)) {
            // on the body: the view's lead on it taken off (the hands are the player's, on the view)
            const float3 hand = float4_rotate_float3(quaternion_inverse(frame.rotation),
                float3_sub(float3_add(zox_getv(arm.bones[arm.length - 1], Position3D), xr_stick_lead_now(world, character)), frame.position));
            if (f > 140 && f < 150) {
                zox_tst_xr_body_hand_still = hand;
                zox_tst_xr_body_hand_seen = 1;
            }
            if (f > 156 && f < 208 && zox_tst_xr_body_hand_seen) {
                zox_tst_xr_body_hand_walking = float_max(zox_tst_xr_body_hand_walking, float3_distance(hand, zox_tst_xr_body_hand_still));
            }
        }
    }
    if (f == 60) {
        zox_tst_xr_body_facing = zox_getv(character, Rotation3D);
    }
    if (f > 60 && f < 130) {
        xr_sim_head_euler.y = 0.3f;     // looked left, short of the body easing after it (xr_body_follow_start)
        xr_sim_head_euler.x = 0.3f;     // and up
    }
    if (f == 60) {
        zox_tst_xr_body_look_from = zox_getv(character, Position3D);
        zox_tst_xr_body_feet_planting = zox_has(get_skeleton(world, character), PlantFeet) && zox_tst_xr_body_feet_get(world, character, zox_tst_xr_body_feet);
    }
    if (f == 129 && zox_tst_xr_body_feet_planting) {
        float3 feet[2];
        if (zox_tst_xr_body_feet_get(world, character, feet)) {
            zox_tst_xr_body_feet_moved = float_max(float3_distance(feet[0], zox_tst_xr_body_feet[0]), float3_distance(feet[1], zox_tst_xr_body_feet[1]));
        }
    }
    if (f == 129) {
        const float3 drift = float3_sub(zox_getv(character, Position3D), zox_tst_xr_body_look_from);
        zox_tst_xr_body_look_drift = sqrtf(drift.x * drift.x + drift.z * drift.z);
        const float4 now = zox_getv(character, Rotation3D);
        zox_tst_xr_body_facing_turn = 1 - fabsf(float4_dot(now, zox_tst_xr_body_facing));
        // the camera looks (-z) where the head does: the body, then the head
        const float3 look = float4_rotate_float3(zox_getv(xr_camera, Rotation3D), float3_backward);
        const float3 want = float4_rotate_float3(quaternion_rotate(xr_body_rotation(world, character), xr_head_now_rotation), float3_backward);
        zox_tst_xr_body_look = float3_dot(look, want);
        xr_sim_head_euler = float3_zero;
    }
    if (f == 149) {
        zox_tst_xr_body_from = zox_getv(character, Position3D);
    }
    if (f >= 150 && f < 210) {
        xr_sim_script_left_stick = (float2) { 0, 1 };
    }
    {
        // the view's speed: the eyes (the body's would speed up and slide, the move's physics)
        const float3 p = zox_tst_xr_body_eyes();
        if (f >= 150 && f < 210) {
            zox_tst_xr_body_lead_most = float_max(zox_tst_xr_body_lead_most, float3_length(xr_stick_lead));
        }
        if (f == 240) {
            zox_tst_xr_body_lead_after = float3_length(xr_stick_lead);
        }
        if (f >= 153 && f < 210 && zox_tst_xr_body_dt_last > 0) {
            const float3 d = float3_sub(p, zox_tst_xr_body_last);
            const float speed = sqrtf(d.x * d.x + d.z * d.z) / zox_tst_xr_body_dt_last;
            zox_tst_xr_body_speed_min = float_min(zox_tst_xr_body_speed_min, speed);
            zox_tst_xr_body_speed_max = float_max(zox_tst_xr_body_speed_max, speed);
        }
        zox_tst_xr_body_last = p;
        zox_tst_xr_body_dt_last = (float) zox_delta_time;
    }
    if (f == 212) {
        zox_tst_xr_body_eyes_last = zox_tst_xr_body_eyes();
    }
    if (f == 153 || f == 213) {
        // the speed it moved this frame (its velocity is after drag: the next frame's is set again)
        const float3 d = float3_sub(zox_tst_xr_body_eyes(), zox_tst_xr_body_eyes_last);
        const float speed = f == 153 ? zox_tst_xr_body_speed_max :
            (zox_tst_xr_body_dt_last > 0 ? sqrtf(d.x * d.x + d.z * d.z) / zox_tst_xr_body_dt_last : 0);
        if (f == 153) {
            zox_tst_xr_body_started = speed;
        } else {
            zox_tst_xr_body_stopped = speed;
        }
    }
    if (f == 210) {
        xr_sim_script_left_stick = float2_zero;
        const float3 moved = float3_sub(zox_getv(character, Position3D), zox_tst_xr_body_from);
        zox_tst_xr_body_walked = sqrtf(moved.x * moved.x + moved.z * moved.z);
    }
    if (f == 240) {
        zox_tst_xr_body_from = zox_getv(character, Position3D);
        zox_tst_xr_body_eyes_from = zox_tst_xr_body_eyes();
        zox_tst_xr_body_head_from = zox_getv(xr_body_head(world, xr_camera), Position3D);
        xr_sim_script_head_position = (float3) { 0.3f, 0, 0 };
    }
    if (f == 250) {
        const float3 moved = float3_sub(zox_getv(character, Position3D), zox_tst_xr_body_from);
        zox_tst_xr_body_room = sqrtf(moved.x * moved.x + moved.z * moved.z);
        zox_tst_xr_body_lean_eyes = zox_tst_xr_body_across(zox_tst_xr_body_eyes(), zox_tst_xr_body_eyes_from);
        zox_tst_xr_body_lean_head = zox_tst_xr_body_across(zox_getv(xr_body_head(world, xr_camera), Position3D), zox_tst_xr_body_head_from);
        xr_sim_script_head_position = float3_zero;
    }
    // a wall: a pillar of bricks 1m ahead along the room's x, then the head walks 2m at it in the room
    if (f == 260) {
        const entity terrain = zox_get_link(world, character, TerrainLink);
        const entity realm = zox_get_link(world, character, RealmLink);
        const entity bricks = zox_valid(realm) ? zox_get_child_by_id(world, realm, zox_id(BlockBricks)) : 0;
        if (zox_valid(terrain) && zox_valid(bricks)) {
            const float scale = zox_getv(terrain, BlockScale);
            zox_tst_xr_body_wall_dir = float3_normalize(float4_rotate_float3(xr_body_rotation(world, character), (float3) { 1, 0, 0 }));
            zox_tst_xr_body_from = zox_getv(character, Position3D);
            // a slab 1m to 1.75m ahead, 2m wide, from under the feet to 2.5m up (clear of the body: one built
            //  around it walked it out through the wall)
            const byte index = zox_getv(bricks, BlockIndex);
            const float3 side = float3_cross(float3_up, zox_tst_xr_body_wall_dir);
            int placed = 0;
            for (float ahead = 1.0f; ahead <= 1.75f; ahead += scale * 0.5f) {
                for (float across = -1; across <= 1; across += scale * 0.5f) {
                    for (float up = -1; up <= 2.5f; up += scale * 0.5f) {
                        const float3 p = float3_add(zox_tst_xr_body_from, float3_add(float3_add(
                            float3_scale(zox_tst_xr_body_wall_dir, ahead), float3_scale(side, across)), (float3) { 0, up, 0 }));
                        placed += terrain_queue_voxel(world, terrain, real_position_to_block_position(p, scale), index, 0);
                    }
                }
            }
            zox_tst_xr_body_wall_built = placed > 0;
            zox_log("[tst] xr_body: a wall of [%i] bricks, block scale [%f]", placed, scale);
        }
    }
    if (f > 320 && f <= 420) {
        xr_sim_script_head_position = (float3) { (f - 320) * 0.02f, 0, 0 };
    }
    if (f == 440) {
        zox_tst_xr_body_wall_moved = float3_dot(float3_sub(zox_getv(character, Position3D), zox_tst_xr_body_from), zox_tst_xr_body_wall_dir);
        xr_sim_script_head_position = float3_zero;
    }
    if (f == 450) {
        zox_tst_xr_body_from = zox_getv(character, Position3D);
        zox_tst_xr_body_eyes_from = zox_tst_xr_body_eyes();
        xr_sim_script_head_position = (float3) { 0, -0.3f, 0 };
    }
    if (f == 480) {
        zox_tst_xr_body_crouch = zox_tst_xr_body_eyes_from.y - zox_tst_xr_body_eyes().y;
        const entity skeleton = get_skeleton(world, character);
        zox_tst_xr_body_crouch_drop = zox_has(skeleton, HipsShift) ? -zox_getv(skeleton, HipsShift).y : 0;
        const BoneLinks* bones = zox_get(skeleton, BoneLinks);
        ik_leg leg;
        for (int i = 0; bones && i < bones->length; i++) {
            if (zox_valid(bones->value[i]) && zox_has(bones->value[i], ThighBone) && ik_leg_find(world, bones->value[i], &leg)) {
                zox_tst_xr_body_crouch_knee = float_min(zox_tst_xr_body_crouch_knee, fabsf(zox_getv(leg.calf, LocalRotation3D).w));
            }
        }
        const float3 drift = float3_sub(zox_getv(character, Position3D), zox_tst_xr_body_from);
        zox_tst_xr_body_crouch_drift = sqrtf(drift.x * drift.x + drift.z * drift.z);
        xr_sim_script_head_position = float3_zero;
    }
    if (f == 495) {
        zox_tst_xr_body_facing = zox_getv(character, Rotation3D);
        zox_tst_xr_body_turn_room = xr_body_rotation(world, character);
    }
    if (f >= 500 && f < 560) {
        xr_sim_head_euler.y = (float) M_PI;     // turned round in the room
    }
    if (f == 559) {
        const float4 now = zox_getv(character, Rotation3D);
        zox_tst_xr_body_turned = 2 * acosf(float_min(1, fabsf(float4_dot(now, zox_tst_xr_body_facing))));
        zox_tst_xr_body_turn_room_moved = 2 * acosf(float_min(1, fabsf(float4_dot(xr_body_rotation(world, character), zox_tst_xr_body_turn_room))));
        xr_sim_head_euler = float3_zero;
    }
    // a headset's frame rate from here
    if (f >= 572 && f < 620) {
        zox_delta_time_override = 1.0 / 72.0;
        zox_delta_time_override_count = 2;
    }
    if (f == 580) {
        zox_tst_xr_body_from = zox_getv(character, Position3D);
        xr_sim_script_head_position = (float3) { -0.8f, 0, 0 };     // away from the wall
    }
    if (f == 610) {
        zox_tst_xr_body_far_moved = zox_tst_xr_body_across(zox_getv(character, Position3D), zox_tst_xr_body_from);
        xr_sim_script_head_position = float3_zero;
    }
    // bending down: the neck 0.3m ahead (the room's -z) and 0.5m lower
    if (f == 640) {
        // less what it still owed the lean back (xr_stick_lead: room steps are lead, the move walks it after)
        zox_tst_xr_body_from = float3_add(zox_getv(character, Position3D), xr_stick_lead);
        xr_sim_head_euler = (float3) { -0.8f, 0, 0 };   // looking down
        xr_sim_script_head_position = (float3) { 0, -0.5f, -0.3f };
    }
    if (f == 670) {
        zox_tst_xr_body_bend_moved = zox_tst_xr_body_across(zox_getv(character, Position3D), zox_tst_xr_body_from);
        const entity skeleton = get_skeleton(world, character);
        zox_tst_xr_body_bend_back = zox_getv(skeleton, HipsShift).z;
        zox_tst_xr_body_bend_pitch = 2 * acosf(float_min(1, fabsf(zox_getv(skeleton, SpineLean).w)));
        zox_tst_xr_body_bend_view_off = float3_length(xr_body_view_off);
        // the eyes where the player's are: the real eyes' place in the room, on the room's place in the world
        xr_body_frame frame;
        if (xr_body_frame_get(world, xr_camera, xr_head_now_rotation, xr_head_now_position, &frame)) {
            zox_tst_xr_body_bend_eyes = float3_distance(zox_tst_xr_body_eyes(), xr_body_frame_point(frame, xr_head_now_position));
        }
        xr_sim_head_euler = float3_zero;
        xr_sim_script_head_position = float3_zero;
    }
    // recentred (the system button): the room's turn on the body goes to the body, the view still
    if (f == 690) {
        zox_tst_xr_body_recentre_room = xr_body_rotation(world, character);
        xr_recentred = 1;
    }
    if (f == 692) {
        zox_tst_xr_body_recentre_room_moved = 2 * acosf(float_min(1, fabsf(float4_dot(xr_body_rotation(world, character), zox_tst_xr_body_recentre_room))));
        zox_tst_xr_body_recentre_turn = 2 * acosf(float_min(1, fabsf(xr_body_room_turn.w)));
    }
    return f > zox_tst_xr_body_end;
}

void zox_tst_xr_body_check(ecs* world) {
    {
        const float scale = xr_body_scale(world, xr_body_character(world));
        zox_log("[tst] xr_body: looking about the body moved [%.4f]", zox_tst_xr_body_look_drift);
        zox_log("[tst] xr_body: the feet planted [%i], moved looking about [%.4f]", zox_tst_xr_body_feet_planting, zox_tst_xr_body_feet_moved);
        zox_tst_check(zox_tst_xr_body_feet_planting, "the body's feet aren't planted");
        zox_tst_check(zox_tst_xr_body_feet_moved >= 0 && zox_tst_xr_body_feet_moved < 0.01f, "looking about the feet moved [%f]", zox_tst_xr_body_feet_moved);
        zox_tst_check(zox_tst_xr_body_look_drift >= 0 && zox_tst_xr_body_look_drift < 0.01f, "looking about moved the body [%f]", zox_tst_xr_body_look_drift);
        zox_log("[tst] xr_body: leaning 0.3m the eyes went [%.3f] (want [%.3f]), the head bone [%.3f], the body [%.3f]",
            zox_tst_xr_body_lean_eyes, 0.3f * scale, zox_tst_xr_body_lean_head, zox_tst_xr_body_room);
        zox_tst_check(fabsf(zox_tst_xr_body_lean_eyes - 0.3f * scale) < 0.02f, "leaning 0.3m moved the eyes [%f]", zox_tst_xr_body_lean_eyes);
        zox_tst_check(zox_tst_xr_body_lean_head > zox_tst_xr_body_lean_eyes * 0.6f, "leaning, the head bone [%f] lagged the eyes [%f]", zox_tst_xr_body_lean_head, zox_tst_xr_body_lean_eyes);
        zox_tst_check(zox_tst_xr_body_room < 0.3f * scale * 0.5f, "leaning 0.3m the body walked [%f], not leaned", zox_tst_xr_body_room);
    }
    for (byte i = 0; i < 2; i++) {
        zox_tst_check(zox_valid(xr_controllers[i]) && !zox_has(xr_controllers[i], Disabled), "the xr controller [%i] is disabled playing", i);
    }
    {
        entity devices[zox_children_capacity];
        const uint length = zox_get_children_by_id(world, zox_players[0], devices, zox_children_capacity, zox_id(Device));
        for (uint j = 0; j < length; j++) {
            zox_tst_check(zox_has(devices[j], XrController) || zox_has(devices[j], DeviceFeeder),
                "the device [%s] can switch the device mode off the xr controllers", zox_getn(devices[j]));
        }
    }
    zox_log("[tst] xr_body: eyes off the camera [%.4f], facing turned [%.5f], look [%.4f], walked [%.3f], room [%.3f]",
        zox_tst_xr_body_worst_eyes, zox_tst_xr_body_facing_turn, zox_tst_xr_body_look, zox_tst_xr_body_walked, zox_tst_xr_body_room);
    zox_tst_check(zox_tst_xr_body_worst_eyes < 0.02f, "the eyes left the camera by [%f]", zox_tst_xr_body_worst_eyes);
    zox_tst_check(zox_tst_xr_body_facing_turn < 0.0001f, "the head's turn turned the body [%f]", zox_tst_xr_body_facing_turn);
    zox_tst_check(zox_tst_xr_body_look > 0.99f, "the camera doesn't look where the head does [%f]", zox_tst_xr_body_look);
    zox_log("[tst] xr_body: the view's speed 3 frames in [%.3f] of [%.3f], 3 frames after [%.3f]", zox_tst_xr_body_started, max_velocity3D.y, zox_tst_xr_body_stopped);
    zox_log("[tst] xr_body: the view led the body by at most [%.3f] walking, [%.3f] half a second after", zox_tst_xr_body_lead_most, zox_tst_xr_body_lead_after);
    // the body slides ~10cm past the view as it stops (its push and friction brake it), then steps back: ~2cm left
    zox_tst_check(zox_tst_xr_body_lead_after < 0.03f, "the body isn't back under the view [%f] half a second after", zox_tst_xr_body_lead_after);
    zox_log("[tst] xr_body: walking speed per frame [%.4f to %.4f]", zox_tst_xr_body_speed_min, zox_tst_xr_body_speed_max);
    zox_tst_check(zox_tst_xr_body_speed_min > max_velocity3D.y * 0.97f && zox_tst_xr_body_speed_max < max_velocity3D.y * 1.03f,
        "walking speed bumped, [%f to %f] of [%f]", zox_tst_xr_body_speed_min, zox_tst_xr_body_speed_max, max_velocity3D.y);
    zox_tst_check(zox_tst_xr_body_started > max_velocity3D.y * 0.97f, "the stick ramped up, not at speed [%f]", zox_tst_xr_body_started);
    zox_tst_check(zox_tst_xr_body_stopped < 0.05f, "let go the view coasted [%f]", zox_tst_xr_body_stopped);
    zox_tst_check(zox_tst_xr_body_walked > 0.3f, "the left stick didn't walk the character [%f]", zox_tst_xr_body_walked);
    zox_log("[tst] xr_body: walking, the right hand shifted on the body by [%.4f] from standing", zox_tst_xr_body_hand_walking);
    zox_tst_check(zox_tst_xr_body_hand_walking >= 0, "no right hand held on its controller");
    zox_tst_check(zox_tst_xr_body_hand_walking < 0.005f, "walking, the hand trails its controller by [%f]", zox_tst_xr_body_hand_walking);
    zox_log("[tst] xr_body: walked 2m in the room at a wall 1m away, got [%.3f]", zox_tst_xr_body_wall_moved);
    zox_tst_check(zox_tst_xr_body_wall_built, "no wall built");
    zox_tst_check(zox_tst_xr_body_wall_moved > 0.2f && zox_tst_xr_body_wall_moved < 0.95f, "the room's walk went [%f] at a wall 1m away", zox_tst_xr_body_wall_moved);
    // scaled to the body: the character's height over the player's (fun/scale.c)
    const float scale = xr_body_scale(world, xr_body_character(world));
    zox_log("[tst] xr_body: scale [%.3f] (the character [%.3f] tall, the player [%.2f])", scale, scale * xr_player_height, xr_player_height);
    zox_tst_check(scale > 0.4f && scale < 0.8f, "the scale [%f] isn't a 1m character's over a 1.7m player's", scale);
}

void zox_tsts_xr_body(ecs* world) {
    zox_tst_add("xr_body", zox_tst_xr_body_ready, zox_tst_xr_body_check, 150);
    // game flow, failing (doc/todo.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("xr_body");
    zox_tst_set_setup("xr_body", zox_tst_xr_sim_setup, 1);
}
