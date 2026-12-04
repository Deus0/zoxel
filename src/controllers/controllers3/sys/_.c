// controller
#include "movement.c"
#include "move.c"
#include "rotation.c"
#include "orbit.c"
#include "jump.c"
#include "auto_jump.c"
#include "trigger.c"
#include "flying.c"
#include "cameras.c"
#include "shortcuts.c"
#include "actions.c"
#include "dialogue_begin.c"
#include "dialogue_player.c"
#include "dialogue_face.c"
#include "dialogue_exit.c"
#include "dialogue_end.c"
#include "head_camera.c"
#include "walk.c"
#include "freeroam.c"

void zox_systems_controllers3(ecs *world) {
    zox_system(
        player3d_move_system,
        zoxp_update,
        [in] players.PlayerState,
        [none] players.Player
    );
    // after the input: every player character walks and turns by what it wants (later npcs too, doc/plans/movement.md)
    zox_system(
        character3_move_system,
        zoxp_update,
        [in] characters3.MoveDirection,
        [in] characters3.FaceDirection,
        [in] physics3.Velocity3D,
        [in] physics3.Omega3D,
        [out] transforms3.Rotation3D,
        [out] physics3.Acceleration3D,
        [out] physics3.Alpha3D,
        [none] players.PlayerCharacter
    );
    zox_system(
        player_fly_system,
        zoxp_update,
        [in] players.PlayerState,
        [in] inputs.DeviceMode,
        [none] players.Player
    );
    // after physics moved its target (zoxp_trails_sync, a barrier), before the camera's matrix: aimed at where the
    //  character is drawn, not where it was (before physics, the camera shook as it walked)
    zox_system(
        orbit_camera_system,
        zoxp_trails,
        [in] players.PlayerState,
        [none] players.Player
    );
    zox_system(
        player3_rotate_system,
        zoxp_update,
        [in] players.PlayerState,
        [none] players.Player
    );
    zox_system(
        player3d_jump_system,
        zoxp_update,
        [in] players.PlayerState,
        [in] inputs.DeviceMode,
        [none] players.Player
    );
    zox_system(
        player_auto_jump_system,
        zoxp_update,
        [in] players.PlayerState,
        [none] players.Player
    );
    zox_system_1(
        actions_shortcut_system,
        zoxp_spawn,
        [in] players.PlayerState,
        [none] players.Player
    );
    zox_system(
        player3d_trigger_system,
        zoxp_update,
        [in] players.PlayerState,
        [none] players.Player
    );
    // third person (F2, the right stick pushed): off till it's fixed (doc/todo.md)
#ifdef zox_third_person_toggle
    zox_system_1(
        player_toggle_camera_system,
        zoxp_spawn,
        [in] players.PlayerState,
        [none] players.Player
    );
#endif
    // flying (free roam, F1): debug builds only
// #ifdef zox_debug
    zox_system_1(
        free_roam_toggle_system,
        zoxp_spawn,
        [in] players.PlayerState,
        [none] players.Player
    );
// #endif
    zox_system(
        place_camera_head_system,
        zoxp_update,
        [none] bones.Skeleton,
        [none] bones.SkeletonUpdate,
    );
    // Shortcuts
    zox_system(
        qol_shortcuts_system,
        zoxp_update,
        [none] players.Player
    );
    // Dialogue
    zox_system_1(
        dialogue_begin_system,
        zoxp_spawn,
        [in] core.TriggerActionB,
        [in] vrays.RaycastVoxelData,
    );
    // Spawns animation events
    zox_system_1(
        player_dialogue_system,
        zoxp_spawn, // zoxp_update,
        [out] players.PlayerState
    );
    zox_on_add(camera_player_state_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
    zox_system(
        dialogue_face_system,
        zoxp_update,
        [in] players.PlayerState,
        [none] players.Player
    );
    zox_system(
        dialogue_exit_system,
        zoxp_update,
        [in] core.TriggerActionE,
    );
    zox_system_1(
        dialogue_end_system,
        zoxp_spawn,
        [none] nodes.NodeRun,
        [none] dialogues.DialogueProcess,
        [none] core.Exit,
    );
    zox_system(
        walk_state_system,
        zoxp_update,
        [out] bones.WalkState,
        [none] bones.Skeleton
    );

}
