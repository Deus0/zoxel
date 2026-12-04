#include "load.c"
#include "load_lids.c"
#include "menus.c"
#include "end_game.c"
#include "mouse.c"
#include "mouse_leave.c"
#include "tooltips.c"
#include "tooltip_blink.c"
#include "options.c"
#include "options_tabs.c"
#include "options_disabled.c"
#include "options_resize.c"
#include "scroll.c"
#include "pause_menu.c"
#include "exit.c"
#include "list.c"
#include "layout.c"
#include "font.c"
#include "realm_info.c"

#include "town_enter.c"


#include "ui3_occlusion.c"

#include "ui3_overlap.c"
#include "navigator.c"
#include "taskbar.c"
#include "taskbar_icons.c"
#include "split_screen.c"
#include "coop.c"
#include "realm_name.c"

#include "game_log.c"
#include "terminal.c"

void zox_tsts_huds(ecs* world) {
    zox_tst_add("terminal_args", zox_tst_terminal_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("terminal_args", NULL, 1);
    zox_tst_add("terminal_resize", zox_tst_terminal_resize_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("terminal_resize", NULL, 1);
    zox_tst_add("pause_menu", zox_tst_pause_menu_ready, zox_tst_pause_menu_check, 60);
    zox_tst_set_setup("pause_menu", zox_tst_void_setup, 1);
    zox_tst_add("taskbar_lifecycle", zox_tst_taskbar_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_add("taskbar_icons", zox_tst_taskbar_icons_ready, zox_tst_taskbar_icons_check, 20);
    zox_tst_set_setup("taskbar_icons", NULL, 1);
    zox_tst_set_setup("taskbar_lifecycle", NULL, 1);
    zox_tsts_huds_load();
    zox_tsts_huds_load_lids();
    zox_tst_add("menu_flow", zox_tst_menu_flow_ready, zox_tst_menu_flow_check, 120);
    zox_tst_set_game("menu_flow");
    zox_tst_add("end_game_cleanup", zox_tst_end_game_ready, zox_tst_end_game_check, 180);
    // game flow, failing (doc/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("end_game_cleanup");
    zox_tst_set_setup("end_game_cleanup", NULL, 1);
    zox_tst_set_setup("menu_flow", zox_tst_level_setup, 1);
    zox_tst_add("realm_name_input", zox_tst_realm_name_input_ready, zox_tst_realm_name_input_check, 60);
    zox_tst_set_setup("realm_name_input", NULL, 1);
    zox_tst_add("split_screen", zox_tst_split_screen_ready, zox_tst_split_screen_check, 180);
    zox_tst_set_setup("split_screen", zox_tst_level_setup, 1);
    zox_tst_add("split_screen_game", zox_tst_split_screen_ready, zox_tst_split_screen_check, 180);
    // game flow, failing (doc/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("split_screen_game");
    zox_tst_set_setup("split_screen_game", zox_tst_split_screen_game_setup, 1);
    zox_tsts_coop(world);
    zox_tsts_game_log(world);
    zox_tst_add("mouse_click", zox_tst_mouse_click_ready, zox_tst_mouse_click_check, 60);
    zox_tst_set_setup("mouse_click", NULL, 1);
    zox_tst_add("mouse_leave", zox_tst_mouse_leave_ready, zox_tst_mouse_leave_check, 60);
    zox_tst_set_setup("mouse_leave", NULL, 1);
    zox_tst_add("ui_leaks", zox_tst_ui_leaks_ready, zox_tst_ui_leaks_check, 120);
    zox_tst_set_setup("ui_leaks", NULL, 1);
    zox_tst_add("tooltips", zox_tst_tooltips_ready, zox_tst_tooltips_check, 120);   // 40 rounds: ~100s on a busy llvmpipe
    zox_tst_set_setup("tooltips", NULL, 1);
    zox_tst_add("tooltip_blink", zox_tst_tooltip_blink_ready, zox_tst_tooltip_blink_check, 60);
    zox_tst_set_setup("tooltip_blink", NULL, 1);
    zox_tst_add("options_toggle", zox_tst_options_toggle_ready, zox_tst_options_toggle_check, 60);
    zox_tst_set_setup("options_toggle", NULL, 1);
    zox_tst_add("scroll_wheel", zox_tst_scroll_wheel_ready, zox_tst_scroll_wheel_check, 60);
    zox_tst_set_setup("scroll_wheel", NULL, 1);
    zox_tst_add("exit_menu", zox_tst_exit_menu_ready, zox_tst_exit_check, 60);
    zox_tst_set_setup("exit_menu", NULL, 1);
    zox_tst_set_exits("exit_menu");
    zox_tst_add("exit_game", zox_tst_exit_game_ready, zox_tst_exit_check, 90);
    zox_tst_set_exits("exit_game");
    zox_tst_add("list_order", zox_tst_list_order_ready, zox_tst_list_order_check, 60);
    zox_tst_set_setup("list_order", NULL, 1);
    zox_tst_add("options_tabs", zox_tst_options_tabs_ready, zox_tst_options_tabs_check, 60);
    zox_tst_set_setup("options_tabs", NULL, 1);
#ifndef zox_headless
    zox_tst_add("options_resize", zox_tst_options_resize_ready, zox_tst_options_resize_check, 60);
    zox_tst_set_setup("options_resize", NULL, 1);
#endif
    zox_tst_add("ui_layout", zox_tst_ui_layout_ready, zox_tst_ui_layout_check, 90);
    zox_tst_set_setup("ui_layout", NULL, 1);
    zox_tst_add("options_disabled", zox_tst_options_disabled_ready, zox_tst_options_disabled_check, 60);
    zox_tst_set_setup("options_disabled", NULL, 1);
    zox_tst_add("font_glyphs", zox_tst_font_glyphs_ready, zox_tst_font_glyphs_check, 60);
    zox_tst_set_setup("font_glyphs", NULL, 1);
    zox_tst_add("realm_info", zox_tst_realm_info_ready, zox_tst_realm_info_check, 60);
    zox_tst_set_setup("realm_info", NULL, 1);
    zox_tsts_town_enter(world);
    zox_tsts_ui3_occlusion(world);
    zox_tsts_ui3_overlap(world);
    zox_tsts_navigator(world);
}
