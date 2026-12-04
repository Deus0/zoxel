//#define max_settings 256
#include "dat/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/arg.c"

void import_settings(ecs* world) {
    zox_module(settings);
    zox_components_settings(world);
    zox_systems_settings(world);
    zox_on_add(set_setting_arg_event, [none] args.ArgInvoke);
    add_hook_spawn_prefabs(spawn_prefabs_settings);
}
