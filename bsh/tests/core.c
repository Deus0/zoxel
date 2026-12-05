// Standalone test entry point for bsh/tests/core.sh.
#include "defines.c"
#include "includes.c"
#include "_/_.c"

int main(int argc, char* argv[]) {
    ecs* world = zox_ecs(argc, argv);
    zox_add_module(core);
    run_hook_terminal_command(world, argv, argc);
    if (!zox_tst_name) {
        return EXIT_FAILURE;
    }
    while (running) {
        update_ecs(world);
    }
    zox_tst_main_ended();
    return zox_exit_code;
}
