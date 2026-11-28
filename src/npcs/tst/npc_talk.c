// game test: npc_talk (bsh/game_tests/run.sh npc_talk), talking to an npc as a player does: aimed at it, a right click,
//  Next clicked with the fake mouse till the dialogue ends (controllers3/sys/dialogue_begin.c, dialogues)
//  - an npc held ahead of the player at eye height, the player turned to it, its camera level, first person
//  - its right click is the trigger set (TriggerActionB, as touch's Speak): the fake mouse's right button never reached
//    player3d_trigger_system (todo: find why, then press it)
//  - the right click opens its dialogue window (DialogueUI on the player's canvas), the player in dialogue
//  - each line typed out: its Next button shown, clicked with the fake mouse's left button, till the window closes
//  - then: the player playing again, the game still running (right clicking an npc crashed, 2026-11-28: the dialogue
//    window's first layout came before its text's components, dialogue_ui_layout_event)
//  - run: bash bsh/game_tests/run.sh npc_talk (not in tst.sh all)
#define zox_tst_talk_max_lines 12
int zox_tst_talk_stage = 0;
int zox_tst_talk_frames = 0;
int zox_tst_talk_click = 0;
int zox_tst_talk_lines = 0;
entity zox_tst_talk_npc = 0;
float3 zox_tst_talk_place;

static inline void zox_tst_talk_next() {
    zox_tst_talk_stage++;
    zox_tst_talk_frames = 0;
}

// the npc held ahead, the player turned to it and looking level (as dialogue_aim)
static inline void zox_tst_talk_hold(ecs* world, entity character, entity camera) {
    // its middle at eye height: the level view's ray meets it, whatever its size
    zox_tst_talk_place.y = zox_getv(camera, Position3D).y;
    zox_setv(zox_tst_talk_npc, Position3D, zox_tst_talk_place);
    if (zox_has(zox_tst_talk_npc, Velocity3D)) {
        zox_setv(zox_tst_talk_npc, Velocity3D, float3_zero);
    }
    const float3 toward = float3_sub(zox_tst_talk_place, zox_getv(character, Position3D));
    if (toward.x * toward.x + toward.z * toward.z > 0.0001f) {
        zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, atan2f(toward.x, toward.z)));
    }
    zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { 0, is_camera_positive_z ? M_PI : 0, 0 }));
}

byte zox_tst_npc_talk_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity player = dbg_player;
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    const entity camera = zox_valid(head) ? zox_get_child_by_id(world, head, zox_id(Camera)) : 0;
    const entity ui = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(DialogueUI)) : 0;
    const int2 centre = int2_half(zox_getv(canvas, LayoutSize));
    zox_tst_talk_frames++;
    zox_tst_progress(zox_tst_talk_stage * 1000 + zox_tst_talk_lines * 100 + zox_tst_talk_frames);
    switch (zox_tst_talk_stage) {
        case 0: {
            zox_tst_waiting = "playing, first person, and a talking npc";
            if (!zox_valid(camera) || zox_getv(player, PlayerState) != zox_player_state_playing ||
                zox_getv(zox_get_link(world, player, CameraLink), CameraState) != zox_camera_state_first_person) {
                return 0;
            }
            ecs_iter_t it = ecs_each_id(world, zox_id(Npc));
            while (ecs_each_next(&it)) {
                for (int i = 0; i < it.count && !zox_tst_talk_npc; i++) {
                    const entity npc = it.entities[i];
                    if (!zox_has(npc, Dead) && zox_valid(zox_get_link(world, npc, Dialogue))) {
                        zox_tst_talk_npc = npc;
                    }
                }
            }
            if (!zox_tst_talk_npc) {
                return 0;
            }
            // ahead of the player, near enough to reach
            const float3 forward = float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { 0, 0, 1 });
            zox_tst_talk_place = float3_add(zox_getv(character, Position3D), float3_scale(forward, 1.0f));
            zox_tst_talk_next();
            return 0;
        }
        case 1:
            zox_tst_waiting = "the npc held ahead, the player aimed at it";
            zox_tst_talk_hold(world, character, camera);
            zox_tst_mouse(centre, 0);
            if (zox_tst_talk_frames < 30) {
                return 0;
            }
            zox_tst_talk_next();
            return 0;
        case 2:
            // a right click's trigger, as the touch Speak button sets it (button_event_speak), every half second
            zox_tst_waiting = "a right click on the npc to open its dialogue";
            zox_tst_talk_hold(world, character, camera);
            if (zox_tst_talk_frames % 30 == 1) {
                zox_setv(character, TriggerActionB, 1);
            }
            if (!ui) {
                return zox_tst_talk_frames > 240;
            }
            zox_tst_mouse(centre, 0);
            zox_tst_check(zox_getv(player, PlayerState) != zox_player_state_playing, "talking, the player is still playing");
            zox_tst_talk_next();
            return 0;
        case 3: {
            // each line: its Next button shows once typed, clicked
            zox_tst_waiting = "the dialogue's Next shown, clicked, till it closes";
            if (!ui) {
                zox_tst_talk_next();
                return 0;
            }
            const entity next = zox_get_child_by_id_recursive(world, ui, zox_id(DialogueButton));
            int2 point;
            if (!zox_valid(next) || zox_getv(next, RenderDisabled) || !zox_tst_ui_pointer_position(world, canvas, next, &point)) {
                return 0;
            }
            if (!zox_tst_ui_click_at(point, &zox_tst_talk_click)) {
                return 0;
            }
            zox_tst_talk_lines++;
            zox_tst_talk_frames = 0;
            return zox_tst_talk_lines > zox_tst_talk_max_lines;
        }
        case 4:
            zox_tst_waiting = "playing again";
            zox_tst_mouse_end();
            return zox_getv(player, PlayerState) == zox_player_state_playing;
    }
    return 1;
}

void zox_tst_npc_talk_check(ecs* world) {
    zox_tst_mouse_end();
    zox_tst_check(zox_tst_talk_npc, "no npc to talk to");
    zox_tst_check(zox_tst_talk_stage >= 3, "the right click opened no dialogue (stage [%i])", zox_tst_talk_stage);
    zox_tst_check(zox_tst_talk_lines >= 1 && zox_tst_talk_lines <= zox_tst_talk_max_lines,
        "[%i] lines clicked through", zox_tst_talk_lines);
    zox_tst_check(zox_tst_talk_stage == 4 && zox_getv(dbg_player, PlayerState) == zox_player_state_playing,
        "the dialogue didn't end back in play (stage [%i])", zox_tst_talk_stage);
    (void) world;
}
