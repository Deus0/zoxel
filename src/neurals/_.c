
#include "dat/settings.c"
#include "com/_.c"
#include "pre/prefabs.c"
#include "fun/neuron_util.c"
#include "fun/build_test_brain.c"
#include "fun/binary_brain.c"
#include "sys/_.c"
#include "dbg/_.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_neurals(ecs* world) {
    zox_module(neurals);
    zox_components_neurals(world);
    zox_systems_neurals(world);
    add_hook_spawn_prefabs(spawn_prefabs_neurals);
#ifdef zox_tests
    zox_tsts_neurals();
#endif
}
