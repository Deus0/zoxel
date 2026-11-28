/*
 * +------------------------------------------------------------------+
 * | Zox Module: Controllers                                          |
 * |                                                                  |
 * |  Movement - Cameras - Input Binding - Behaviors - Control State  |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  USES:
 *
 *      - Characters
 *      - Cameras
 *      - UIs
 *
 * */
#include "dat/settings.c"
#include "sys/_.c"
#include "controllers2/_.c"
#include "controllers3/_.c"
#include "free_roam/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif
#ifndef zox_disable_net
    #include "net/_.c"
#endif

void import_controllers(ecs* world) {
    zox_module(controllers);
    zox_systems_controllers(world);
    zox_add_module(controllers2);
    zox_add_module(controllers3);
    zox_add_module(freeroam);
#ifndef zox_disable_net
    zox_add_module(controllersnet);
#endif
#ifdef zox_tests
    zox_tsts_controllers(world);
#endif
}
