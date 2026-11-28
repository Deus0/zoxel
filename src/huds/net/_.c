/*
 * +------------------------------------------------------------------+
 * | Zox Module: Huds Net                                             |
 * |                                                                  |
 * |  Multiplayer Menu - Rooms - Hosting - Pause Label                |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  - Multiplayer (the main menu, add_main_menu_button): the rooms hosting on the lan, a row each to join, a footer
 *      with Back and Host
 *  - Host: a new realm or continue one, its room opens as it plays (NetHosting, games/net)
 *  - the pause menu says the room hosted or joined
 *
 *  Off with zox_disable_net.
 */
zox_tag(MenuMultiplayer);   // the rooms hosting on the lan, a footer to host one
zox_tag(MenuHostPick);      // hosting: a new realm, or the last one
zox_tag(NetRoomRow);        // a row's text in the multiplayer menu (its button's ChildIndex, the room it shows)
zox_tag(NetRoomLabel);      // the pause menu's line: the room hosted or joined

void zoxd_components_netui(ecs* world) {
    zoxd_tag(MenuMultiplayer);
    zoxd_tag(MenuHostPick);
    zoxd_tag(NetRoomRow);
    zoxd_tag(NetRoomLabel);
}

#define zox_net_menu_rows 6         // rooms shown at once
#define zox_net_menu_row_chars 34   // a row's width, in characters (a room's name and its players)

void button_event_net_join_row(ecs* world, ClickEventData event);
void button_event_net_back(ecs* world, ClickEventData event);
void button_event_net_host(ecs* world, ClickEventData event);
void on_closed_menu_multiplayer(ecs* world, ClickEventData event);

// the multiplayer menu: the rooms its net player finds (a row each, net_room_rows_system fills them), a footer with
//  Back and Host; it links its net player (NetLink)
entity spawn_menu_multiplayer(ecs* world, entity player, entity canvas, entity net_player) {
    const byte header_font_size = zox_huds_element_font_size * ui_scale;
    const byte font_size = zox_huds_element_font_size * ui_scale;
    const byte2 header_padding = (byte2) { 10 * ui_scale, 4 * ui_scale };
    const byte2 button_padding = (byte2) { 8 * ui_scale, 4 * ui_scale };
    const int row_gap = 4 * ui_scale;
    const int margin = 8 * ui_scale;
    const int row_height = font_size + button_padding.y * 2;
    const int2 row_size = { zox_net_menu_row_chars * font_size + button_padding.x * 2, row_height };
    const int footer_margin = 2 * ui_scale;
    const int footer_height = row_height + footer_margin * 2;
    int2 body_size = { row_size.x + margin * 2, zox_net_menu_rows * (row_height + row_gap) - row_gap + margin * 2 };
    // never wider than its canvas
    const int max_width = zox_getv(canvas, LayoutSize).x - 8 * ui_scale;
    if (max_width > 0 && body_size.x > max_width) {
        body_size.x = max_width;
    }
    entity footer = 0;
    const entity3 e3 = spawn_window_footer(world, prefab_window, prefab_body, "Multiplayer", canvas, int2_zero,
        body_size, zox_huds_window_anchor, header_font_size, header_padding, &on_closed_menu_multiplayer,
        footer_height, &footer);
    const entity e = e3.x;
    zox_add(e, MenuMultiplayer);
    zox_link(world, e, NetLink, net_player);
    for (int i = 0; i < zox_net_menu_rows; i++) {
        const int2 position = { 0, -margin - i * (row_height + row_gap) - row_height / 2 };
        const entity2 row = spawn_button(world, prefab_button, e3.z, i == 0 ? "Looking for rooms..." : "", position,
            (int2) { int_min(row_size.x, body_size.x - margin * 2), row_height }, (float2) { 0.5f, 1 },
            zox_alignment_centre, font_size, button_padding, button_fill, button_outline, button_font_fill,
            button_font_outline);
        zox_setv(row.x, ChildIndex, i);
        zox_setv(row.x, ClickEvent, &button_event_net_join_row);
        zox_set_unique_name(row.x, "net_room_row");
        zox_add(row.y, NetRoomRow);
    }
    // Back on the footer's left, Host on its right
    const entity2 back = spawn_button(world, prefab_button, footer, "Back", (int2) { footer_margin, 0 }, int2_zero,
        (float2) { 0, 0.5f }, zox_alignment_left, font_size, button_padding, button_fill, button_outline,
        button_font_fill, button_font_outline);
    zox_setv(back.x, MeshAlignment, zox_alignment_left);
    zox_setv(back.x, ClickEvent, &button_event_net_back);
    zox_set_unique_name(back.x, "net_back");
    const entity2 host = spawn_button(world, prefab_button, footer, "Host", (int2) { -footer_margin, 0 }, int2_zero,
        (float2) { 1, 0.5f }, zox_alignment_right, font_size, button_padding, button_fill, button_outline,
        button_font_fill, button_font_outline);
    zox_setv(host.x, MeshAlignment, zox_alignment_right);
    zox_setv(host.x, ClickEvent, &button_event_net_host);
    zox_set_unique_name(host.x, "net_host");
    zox_add_tooltip_text(world, host.x, "Host a game");
    (void) player;
    return e;
}

void button_event_net_host_new(ecs* world, ClickEventData event);
void button_event_net_host_continue(ecs* world, ClickEventData event);
void button_event_net_host_back(ecs* world, ClickEventData event);

// hosting: a new realm, or continue one (its saves, the load menu), then the room opens as it plays
entity spawn_menu_host_pick(ecs* world, entity player) {
    SpawnListElement elements[3];
    int count = 0;
    elements[count++] = (SpawnListElement) { .text = "New Realm", .on_click = { &button_event_net_host_new } };
    if (has_save_game_directory(game_name)) {
        elements[count++] = (SpawnListElement) { .text = "Continue", .on_click = { &button_event_net_host_continue } };
    }
    elements[count++] = (SpawnListElement) { .text = "Back", .on_click = { &button_event_net_host_back } };
    const entity e = spawn_window_list(world, prefab_window, player, "Host", zox_huds_element_font_size * ui_scale,
        zox_huds_element_font_size * ui_scale, (ClickEvent) { &button_event_net_host_back }, 1, 0, 0,
        zox_huds_window_alignment, zox_huds_window_anchor, byte2_single(zox_huds_list_padding * ui_scale), NULL,
        elements, count, count).x;
    zox_set_unique_name(e, "menu_host_pick");
    zox_add(e, MenuHostPick);
    return e;
}

static inline void net_menu_close(ecs* world, entity canvas, entity id) {
    const entity menu = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, id) : 0;
    if (zox_valid(menu)) {
        close_ui_related_tooltip(world, menu);
        zox_delete(menu);
    }
}

// Multiplayer, from the main menu: browsing begins (a net player asking who's hosting), the rooms found listed
void button_event_menu_multiplayer(ecs* world, ClickEventData event) {
    const entity player = event.clicker;
    const entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    net_menu_close(world, canvas, zox_id(MenuMain));
    spawn_menu_multiplayer(world, player, canvas, net_browse(world, player));
}

// back to the main menu, browsing stopped
void button_event_net_back(ecs* world, ClickEventData event) {
    const entity player = event.clicker;
    const entity canvas = zox_get_link(world, player, CanvasLink);
    net_menu_close(world, canvas, zox_id(MenuMultiplayer));
    net_browse_end(world, player);
    spawn_main_menu(world, player, game_name);
}

void on_closed_menu_multiplayer(ecs* world, ClickEventData event) {
    button_event_net_back(world, event);
}

// a room's row: joins it (its welcome loads its realm, net_join_game_event)
void button_event_net_join_row(ecs* world, ClickEventData event) {
    const entity player = event.clicker;
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(MenuMultiplayer));
    const entity net_player = zox_valid(window) ? zox_get_link(world, window, NetLink) : 0;
    if (!zox_valid(net_player) || zox_has(net_player, NetJoined) || !zox_has(event.clicked, ChildIndex)) {
        return;
    }
    const NetRoomsFound* found = zox_get(net_player, NetRoomsFound);
    const int index = zox_getv(event.clicked, ChildIndex);
    if (index < 0 || index >= found->length) {
        return;
    }
    const NetRoomInfo room = found->value[index];
    // a character seed of its own: others make its body from it (controllers/net)
    const lint seed = (lint) (get_unique_time_seed() ^ ((uint) zox_rand() << 8));
    if (net_join_room(world, net_player, room, seed)) {
        zox_setv(player, Seed, seed);
        zox_log("[net] joining [%s] at [%i.%i.%i.%i:%i]", room.name, room.ip.x, room.ip.y, room.ip.z, room.ip.w,
            room.port);
    }
}

// Host: a new realm or continue one (spawn_menu_host_pick), browsing stopped
void button_event_net_host(ecs* world, ClickEventData event) {
    const entity player = event.clicker;
    const entity canvas = zox_get_link(world, player, CanvasLink);
    net_menu_close(world, canvas, zox_id(MenuMultiplayer));
    net_browse_end(world, player);
    spawn_menu_host_pick(world, player);
}

void button_event_net_host_new(ecs* world, ClickEventData event) {
    const entity player = event.clicker;
    net_menu_close(world, zox_get_link(world, player, CanvasLink), zox_id(MenuHostPick));
    zox_add(player, NetHosting);
    button_event_new_game(world, event);
}

void button_event_net_host_continue(ecs* world, ClickEventData event) {
    const entity player = event.clicker;
    net_menu_close(world, zox_get_link(world, player, CanvasLink), zox_id(MenuHostPick));
    zox_add(player, NetHosting);
    button_event_continue_game(world, event);
}

void button_event_net_host_back(ecs* world, ClickEventData event) {
    const entity player = event.clicker;
    const entity canvas = zox_get_link(world, player, CanvasLink);
    net_menu_close(world, canvas, zox_id(MenuHostPick));
    spawn_menu_multiplayer(world, player, canvas, net_browse(world, player));
}

// a multiplayer menu row's text: the room its index shows (its name and players), joining one, or looking
static inline void net_room_row_text(ecs* world, entity net_player, int index, char* text, int size) {
    text[0] = 0;
    if (!zox_valid(net_player)) {
        return;
    }
    const entity host = net_host_connection(world, net_player);
    const byte joining = zox_valid(host) && zox_getv(host, TargetNetPort) != 0;
    if (joining || zox_has(net_player, NetJoined)) {
        if (index == 0) {
            snprintf(text, size, "Joining %s...", zox_get(net_player, ZoxName)->value);
        }
        return;
    }
    const NetRoomsFound* found = zox_get(net_player, NetRoomsFound);
    if (index < found->length) {
        const NetRoomInfo* room = &found->value[index];
        snprintf(text, size, "%s [%i]", room->name, room->players);
    } else if (index == 0) {
        snprintf(text, size, "Looking for rooms...");
    }
}

// fills the multiplayer menu's rows from its net player's rooms found, as they come and go
void net_room_rows_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(TextData);
    char text[zox_net_menu_row_chars + 16];
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(TextData, text_data);
        const entity row = zox_get_parent(world, e);
        const entity window = zox_get_parent_by_id(world, row, zox_id(MenuMultiplayer));
        if (!zox_valid(window) || !zox_has(row, ChildIndex)) {
            continue;
        }
        net_room_row_text(world, zox_get_link(world, window, NetLink), zox_getv(row, ChildIndex), text, sizeof(text));
        if (!is_zext(text_data, text)) {
            set_zext(text_data, text);
            zox_add(e, Refresh);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_room_rows_system);

// the pause menu's room line: under it, the room the first player hosts or joined, and how many play in it
static inline byte net_room_label_text(ecs* world, entity player, char* text, int size) {
    const entity link = zox_valid(player) ? zox_get_link(world, player, NetLink) : 0;
    if (!zox_valid(link)) {
        return 0;
    }
    const uint players = net_room_players(world, player);
    const char* name = zox_has(link, ZoxName) ? zox_get(link, ZoxName)->value : "";
    if (zox_has(link, NetRoom)) {
        snprintf(text, size, "Hosting %s :%i [%u]", name, zox_getv(link, NetPort), players);
        return 1;
    }
    if (zox_has(link, NetJoined)) {
        snprintf(text, size, "Joined %s [%u]", name, players);
        return 1;
    }
    return 0;
}

void net_pause_label_event(iter* it) {
    zox_sys_world();
    char text[96];
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!net_room_label_text(world, zox_players[0], text, sizeof(text))) {
            continue;
        }
        const byte font_size = zox_huds_element_font_size * ui_scale;
        const entity label = spawn_text(world, prefab_text, e, (int2) { 0, -font_size }, (float2) { 0.5f, 0 }, font_size,
            zox_alignment_centre, byte2_single(2 * ui_scale), text, header_font_fill, header_font_outline);
        zox_set_unique_name(label, "net_room_label");
        zox_add(label, NetRoomLabel);
    }
}

// welcomed into a room: its player's multiplayer menu closes, as the realm loads
void net_joined_menu_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity player = zox_get_link(world, e, NetLink);
        net_menu_close(world, zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0, zox_id(MenuMultiplayer));
    }
}

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_hudsnet(ecs* world) {
    zox_module(hudsnet);
    zoxd_components_netui(world);
    add_main_menu_button("Multiplayer", "Join or host a game on the lan", &button_event_menu_multiplayer);
    zox_system(
        net_room_rows_system,
        zoxp_update,
        [out] texts.TextData,
        [none] hudsnet.NetRoomRow
    );
    zox_on_add(net_pause_label_event, [none] huds.MenuPaused);
    zox_on_add(net_joined_menu_event, [none] networking.NetJoined, [none] networking.NetPlayer);
#ifdef zox_tests
    zox_tsts_huds_net();
#endif
}
