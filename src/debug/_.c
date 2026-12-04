
// TODO: Remove this module, just use module dbg folders
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#if defined(zox_debug) && defined(zox_tests)
#include "ins/visual_tests_tst.c"
#include "ins/gizmos_tst.c"
#endif

void dispose_debug(ecs* world, void* ctx) {
    dispose_amd();
}

void import_debug(ecs* world) {
    zox_module(debug);
    initialize_amd();
    zox_module_dispose(dispose_debug);
    // debug uis: debug builds only (release builds have none but the fps display)
#ifdef zox_debug
    register_visual_tests(world);
    register_gizmos_settings(world);
#ifdef zox_tests
    zox_tst_add("visual_tests", zox_tst_visual_tests_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("visual_tests", NULL, 1);
    zox_tst_add("gizmo_settings", zox_tst_gizmo_settings_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("gizmo_settings", NULL, 1);
#endif
    add_hook_key_down(zox_dbg_test_window_uis);
    add_hook_key_down(zox_dbg_ui_cheats);
    add_hook_key_down(zox_dbg_ui_manual_tests);
    add_hook_key_down(zox_dbg_ui_gizmos);
    add_hook_key_down(zox_dbg_ui_overlays);
#endif
}
