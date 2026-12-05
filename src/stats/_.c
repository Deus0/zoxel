/*
 * +------------------------------------------------------+
 * | Zox Module: Stats                                    |
 * |                                                      |
 * |  Health - Resources - Base Stats - Attributes        |
 * |                                                      |
 * +------------------------------------------------------+
 *
 */
float  combat_regen_mul = 0.25f;
float  sleep_regen_mul = 4;     // asleep in a bed (vodes/beds) it regenerates this much faster
extern entity Sleeping;
#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "ui/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#include "eve/_.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

static void process_arguments_stats(ecs* world, char* args[], int count) {
    for (int i = 1; i < count; i++) {
        if (!strcmp(args[i], "--nouis")) {
            zox_disable(zox_id(character_name_labels_system));
            zox_disable(zox_id(healthbar_spawner_system));
            zox_log("+ [nouis] disabled character labels and healthbars");
        }
    }
}

void import_stats(ecs* world) {
    zox_module(stats);
    zox_components_stats(world);
    zox_systems_stats(world);
    add_hook_terminal_command(process_arguments_stats);
    add_hook_spawn_prefabs(spawn_prefabs_stats);
    add_hook_spawn_prefabs(zox_events_stats);
    zox_add_module(statsui);
#ifdef zox_tests
    zox_tsts_stats(world);
#endif
}
