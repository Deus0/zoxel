// tst: network_menu_rooms, the main menu's Multiplayer lists the rooms hosting, its footer's Host picks how to host
//  - a room hosting on a host port (no game), named [Tst Room]
//  - Multiplayer clicked on the main menu: its window, a row showing [Tst Room [1]] (found by the player's browsing
//    net player), a footer with Back and Host
//  - Host clicked: the host pick (New Realm), the multiplayer window gone, browsing stopped (its net player deleted)
//  - run: bash bsh/tst.sh network_menu_rooms
static byte zox_tst_netui_rooms_stage = 0;
static entity zox_tst_netui_rooms_room = 0;
static entity zox_tst_netui_rooms_window = 0;
static byte zox_tst_netui_rooms_footer = 0;

byte zox_tst_network_menu_rooms_ready(ecs* world) {
    const entity player = dbg_player;
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    if (zox_tst_netui_rooms_stage == 0) {
        zox_tst_waiting = "the main menu";
        const entity main_menu = zox_tst_main_menu(world, player, canvas);
        if (!main_menu) {
            return 0;
        }
        zox_tst_netui_rooms_room = zox_tst_netui_spawn_room(world, "Tst Room", 777, 0);
        if (!zox_tst_netui_rooms_room || !zox_tst_menus_click(world, player, main_menu, button_event_menu_multiplayer,
            "Multiplayer"))
        {
            return 1;
        }
        zox_tst_netui_rooms_stage = 1;
        return 0;
    }
    if (zox_tst_netui_rooms_stage == 1) {
        zox_tst_waiting = "the multiplayer menu to list [Tst Room [1]]";
        zox_tst_netui_rooms_window = zox_tst_menu(world, canvas, zox_id(MenuMultiplayer));
        if (!zox_tst_netui_rooms_window ||
            !zox_tst_netui_text_is(world, zox_tst_netui_row_text_in(world, zox_tst_netui_rooms_window, 0), "Tst Room [1]"))
        {
            return 0;
        }
        const entity footer = zox_get_child_by_id(world, zox_tst_netui_rooms_window, zox_id(WindowFooter));
        zox_tst_netui_rooms_footer = zox_valid(footer) && zox_tst_find_click(world, footer, button_event_net_host) &&
            zox_tst_find_click(world, footer, button_event_net_back);
        if (!zox_tst_menus_click(world, player, footer, button_event_net_host, "Host")) {
            return 1;
        }
        zox_tst_netui_rooms_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the host pick";
    return zox_tst_menu(world, canvas, zox_id(MenuHostPick)) != 0;
}

void zox_tst_network_menu_rooms_check(ecs* world) {
    const entity player = dbg_player;
    const entity canvas = zox_get_link(world, player, CanvasLink);
    zox_tst_check(zox_tst_netui_rooms_footer, "the multiplayer menu's footer has no Host or Back");
    const entity pick = zox_tst_menu(world, canvas, zox_id(MenuHostPick));
    zox_tst_check(pick && zox_tst_find_click(world, pick, button_event_net_host_new), "the host pick has no New Realm");
    zox_tst_check(!zox_tst_menu(world, canvas, zox_id(MenuMultiplayer)), "the multiplayer menu stayed open");
    zox_tst_check(!zox_valid(zox_get_link(world, player, NetLink)), "the player still browses (its net player wasn't deleted)");
}
