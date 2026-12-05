/*
 * +------------------------------------------------------------------+
 * | Zox Module: Games                                                   |
 * |                                                                  |
 * |  Sessions - Modes - Rules - Worlds - Game State                    |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - Games sits above Players
 *      - Handles Game Orchestration
 *      - Spawns Terrain and Player Characters
 *
 *  TODO:
 *
 *      - Remove GameStateTarget and just set directly
 *
 * */
#ifdef zox_tests
#include "tst/level.c"
#endif
#include "dat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#include "games2/_.c"
#include "games2/_.c"
#ifndef zox_disable_net
    #include "net/_.c"
#endif

void import_games(ecs* world) {
    zox_module(games);
#ifdef zox_tests
    add_hook_on_boot(zox_tst_level_boot);
#endif
    zox_components_games(world);
    zox_systems_games(world);
    add_hook_terminal_command(process_arguments_games);
    add_hook_spawn_prefabs(spawn_prefabs_games);
#ifndef zox_disable_net
    zox_add_module(gamesnet);
#endif
    // zox_module_dispose(dispose_games);
    // initialize_events_games();
}

