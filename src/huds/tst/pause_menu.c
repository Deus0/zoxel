// tst: pause_menu, a paused game's menu, and its Return button resuming it without the character attacking
//  - minimal (doc/bugs.md, Game tests to reduce: resume_no_punch): the void player (zox_tst_void_setup, its
//    zox_tst_player_spawn_ready; no game played), the game set paused straight, as game_state_system does (GameState, its target, LastGameState, the core
//    Dirty): its observers spawn the shared canvas and the pause menu (game_state_pause_menu), pause the player
//  - the menu's Return button pressed and released with the fake mouse: nothing on the press (buttons click on
//    release), on release the game and the player play again, the menu goes; the character never attacks (a click
//    on press punched, the same for a dialogue's last option)
//  - run: bash bsh/tst.sh pause_menu
#define zox_tst_pm_hold_frames 4
#define zox_tst_pm_watch_frames 30
int zox_tst_pm_stage = 0;
int zox_tst_pm_frames = 0;
int zox_tst_pm_attacks = 0;
int2 zox_tst_pm_on_return;

// the game set to a state as game_state_system sets it: its observers react to its Dirty
static inline void zox_tst_pm_set_game_state(ecs* world, entity game, byte state) {
    zox_setv(game, LastGameState, zox_getv(game, GameState));
    zox_setv(game, GameState, state);
    zox_setv(game, GameStateTarget, state);
    zox_add(game, Dirty);
}

byte zox_tst_pause_menu_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity player = dbg_player;
    const entity game = zox_get_link(world, player, GameLink);
    // the pause menu's canvas, the shared one (pause_menu_canvas): its buttons' screen positions are on it, not the
    //  player's own (measured there the mouse landed on another window's close button)
    const entity canvas = pause_menu_canvas(world);
    const entity character = zox_tst_player_character(world);
    zox_tst_pm_frames++;
    zox_tst_progress(zox_tst_pm_stage * 1000 + int_min(zox_tst_pm_frames, 999));
    if (zox_tst_pm_stage >= 3 && zox_valid(character) && zox_has(character, TriggerActionA) &&
        zox_getv(character, TriggerActionA)) {
        zox_tst_pm_attacks++;
    }
    switch (zox_tst_pm_stage) {
        case 0:
            // playing, as the game was before it paused
            zox_tst_pm_set_game_state(world, game, zox_game_state_playing);
            break;
        case 1: {
            if (zox_tst_pm_frames == 1) {
                zox_tst_pm_set_game_state(world, game, zox_game_state_paused);
            }
            zox_tst_waiting = "the pause menu, the player paused";
            const entity menu = get_pause_menu(world);
            const entity button = zox_valid(menu) ? zox_tst_find_click(world, menu, &button_event_return_to_game) : 0;
            if (!button || zox_getv(player, PlayerState) != zox_player_state_paused ||
                !zox_tst_ui_pointer_position(world, canvas, button, &zox_tst_pm_on_return)) {
                return 0;
            }
            const entity mouse_ui = zox_valid(local_mouse) ? zox_get_link(world, local_mouse, TextureLink) : 0;
            zox_tst_check(zox_valid(mouse_ui) && zox_get_parent(world, mouse_ui) == canvas,
                "the mouse cursor isn't on the pause overlay canvas");
            break;
        }
        case 2:
            // a left click on nothing first, so the player's on the mouse (its device mode: it raycasts the ui)
            zox_tst_waiting = "a click on nothing";
            zox_tst_mouse((int2) { 4, 4 }, zox_tst_pm_frames < zox_tst_pm_hold_frames);
            if (zox_tst_pm_frames < 2 * zox_tst_pm_hold_frames) {
                return 0;
            }
            break;
        case 3:
            // where the button is once its layout settles, held down
            zox_tst_waiting = "pressing its return button";
            if (zox_tst_pm_frames == zox_tst_pm_hold_frames) {
                const entity menu = get_pause_menu(world);
                const entity button = zox_valid(menu) ? zox_tst_find_click(world, menu, &button_event_return_to_game) : 0;
                zox_tst_check(button && zox_tst_ui_pointer_position(world, canvas, button, &zox_tst_pm_on_return),
                    "the pause menu's return button isn't on screen");
            }
            zox_tst_mouse(zox_tst_pm_on_return, zox_tst_pm_frames > zox_tst_pm_hold_frames);
            if (zox_tst_pm_frames < 2 * zox_tst_pm_hold_frames + 2) {
                return 0;
            }
            zox_tst_check(zox_getv(game, GameStateTarget) == zox_game_state_paused,
                "pressing return resumed the game before its release");
            break;
        case 4:
            zox_tst_waiting = "released, the game and the player playing again";
            zox_tst_mouse(zox_tst_pm_on_return, 0);
            if (zox_getv(game, GameState) != zox_game_state_playing ||
                zox_getv(player, PlayerState) != zox_player_state_playing) {
                return 0;
            }
            break;
        default:
            zox_tst_waiting = "a while after resuming";
            zox_tst_mouse(zox_tst_pm_on_return, 0);
            if (zox_tst_pm_frames < zox_tst_pm_watch_frames) {
                return 0;
            }
            zox_tst_mouse_end();
            return 1;
    }
    zox_tst_pm_stage++;
    zox_tst_pm_frames = 0;
    return 0;
}

void zox_tst_pause_menu_check(ecs* world) {
    zox_tst_mouse_end();
    zox_tst_check(zox_tst_pm_stage > 4, "it stopped at stage [%i]: %s", zox_tst_pm_stage, zox_tst_waiting);
    zox_tst_check(!zox_valid(get_pause_menu(world)), "the pause menu stayed after resuming");
    zox_tst_check(zox_tst_pm_attacks == 0, "the character attacked on [%i] frames from pressing return", zox_tst_pm_attacks);
}
