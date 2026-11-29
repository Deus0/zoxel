/*
 * +------------------------------------------------------------------+
 * | Zox Module: Heights                                              |
 * |                                                                  |
 * |  Elevation - Upwards                                             |
 * |                                                                  |
 * |  Uses: Tunks                                                     |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
byte zox_disable_heights = 0;

#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_heights(ecs* world) {
    zox_module(heights);
    zox_systems_heights(world);
#ifdef zox_tests
    zox_tsts_heights(world);
#endif
}
