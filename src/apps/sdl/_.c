
uint channel_sample_rate = 44100;
#include "wrp/_.c"
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "inputs/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "tst/_.c"

void initialize_sounds() {
    if (nosounds) {
        return;
    }
    // without it the game plays silent, initialize_sdl_audio logs why (no device is a warning, not an error)
    if (initialize_sdl_audio(channel_sample_rate) == EXIT_SUCCESS) {
        audio_enabled = 1;
    }
}

void import_sdl(ecs* world) {
    zox_module(sdl);
    zox_components_sdl(world);
    zox_systems_sdl(world);
    zox_module_dispose(dispose_apps_sdl);
    add_hook_terminal_command(process_terminal_sdl);
    add_hook_spawn_prefabs(spawn_prefabs_sdl);
    initialize_sounds();
    zox_add_module(sdl_inputs);
#ifdef zox_tests
    zox_tsts_sdl();
#endif
    // Setting idk
    // SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
    if (is_on_phosh()) {
        zox_log("Phosh Detected. Disabling Decor.");
        disable_apps_decor = 1;
        fullscreen = 1;
    }
}