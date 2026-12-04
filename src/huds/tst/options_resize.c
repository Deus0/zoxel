// tst: options_resize, the game's window resized with options open: its tab's scrollview stays in its pages, under
//  the tab strip, its scrollbar in it (windows/ins/tabs.c, windows/sys/layout.c window_tab_pages_fit)
//  - opens options from the main menu, resizes the app's window (as SDL does, canvas_resize_input), twice
//  - before: a resize laid the shown tab's scrollview out as big as the body, left where it was under the strip: it
//    and its scrollbar hung below the window
//  - run: bash bsh/tst.sh options_resize
static byte zox_tst_ores_bounds(ecs* world, const CanvasViewport* viewport, entity e, int4* b) {
    if (!zox_valid(e) || !zox_has(e, Position2) || !zox_has(e, LayoutSize)) {
        return 0;
    }
    *b = get_element_pointer_bounds(world, viewport, e, zox_getv(e, Position2), zox_getv(e, LayoutSize));
    return 1;
}

static byte zox_tst_ores_within(int4 inner, int4 outer) {
    return inner.x >= outer.x - 1 && inner.y <= outer.y + 1 && inner.z >= outer.z - 1 && inner.w <= outer.w + 1;
}

// the shown tab's scrollview in its pages, its pages under the strip, its scrollbar in it
static void zox_tst_ores_check(ecs* world, entity canvas, entity options, int2 size) {
    CanvasViewport viewport;
    const entity view = zox_get_link(world, options, ScrollviewLink);
    const entity pages = zox_valid(view) ? zox_get_parent(world, view) : 0;
    const entity body = zox_get_child_by_id(world, options, zox_id(WindowBody));
    const entity scrollbar = zox_valid(view) ? zox_get_child_by_id(world, view, zox_id(Scrollbar)) : 0;
    entity strip = 0;
    iter it = zox_children(world, body);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            strip = it.entities[i] != pages ? it.entities[i] : strip;
        }
    }
    int4 v, p, s, b, bar;
    if (!get_canvas_viewport(world, canvas, &viewport) || !zox_tst_ores_bounds(world, &viewport, view, &v) ||
        !zox_tst_ores_bounds(world, &viewport, pages, &p) || !zox_tst_ores_bounds(world, &viewport, strip, &s) ||
        !zox_tst_ores_bounds(world, &viewport, body, &b)) {
        zox_tst_check(0, "[%ix%i]: the options' body, strip, pages or scrollview has no bounds", size.x, size.y);
        return;
    }
    zox_tst_check(pages != body, "[%ix%i]: the tab's scrollview isn't in pages", size.x, size.y);
    zox_tst_check(zox_tst_ores_within(p, b) && p.w <= s.z + 1, "[%ix%i]: pages [%i %i %i %i] isn't in the body [%i %i %i %i] "
        "under the strip [%i %i %i %i]", size.x, size.y, p.x, p.y, p.z, p.w, b.x, b.y, b.z, b.w, s.x, s.y, s.z, s.w);
    zox_tst_check(zox_tst_ores_within(v, p), "[%ix%i]: the scrollview [%i %i %i %i] isn't in pages [%i %i %i %i]",
        size.x, size.y, v.x, v.y, v.z, v.w, p.x, p.y, p.z, p.w);
    if (zox_valid(scrollbar) && !zox_getv(scrollbar, RenderDisabled) && zox_tst_ores_bounds(world, &viewport, scrollbar, &bar)) {
        zox_tst_check(zox_tst_ores_within(bar, v), "[%ix%i]: the scrollbar [%i %i %i %i] isn't in its scrollview [%i %i %i %i]",
            size.x, size.y, bar.x, bar.y, bar.z, bar.w, v.x, v.y, v.z, v.w);
    }
}

// settled: the options' body, pages, scrollview and scrollbar at the same bounds for a few frames running. A fixed
//  10 frames checked a layout still moving at 864x864 (its pages or its scrollbar a few pixels out, a different one
//  each run), it settles by ~60
static byte zox_tst_ores_settled(ecs* world, entity canvas, entity options) {
    static int4 last[4];
    static int same = 0;
    CanvasViewport viewport;
    const entity view = zox_get_link(world, options, ScrollviewLink);
    const entity parts[4] = {
        zox_get_child_by_id(world, options, zox_id(WindowBody)),
        zox_valid(view) ? zox_get_parent(world, view) : 0,
        view,
        zox_valid(view) ? zox_get_child_by_id(world, view, zox_id(Scrollbar)) : 0,
    };
    if (!get_canvas_viewport(world, canvas, &viewport)) {
        return 0;
    }
    byte moved = 0;
    for (int i = 0; i < 4; i++) {
        int4 b = int4_zero;
        zox_tst_ores_bounds(world, &viewport, parts[i], &b);
        moved |= !int4_equals(b, last[i]);
        last[i] = b;
    }
    same = moved ? 0 : same + 1;
    return same >= 3;
}

byte zox_tst_options_resize_ready(ecs* world) {
    static int stage, frames;
    // within the test window's 460x460 (a hidden window's surface never grows)
    static const int2 sizes[] = { { 440, 300 }, { 300, 440 } };
    const entity player = dbg_player;
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    frames++;
    zox_tst_progress(stage * 1000 + frames);
    const entity main_menu = zox_tst_menu(world, canvas, zox_id(MenuMain));
    const entity options = zox_tst_menu(world, canvas, zox_id(MenuOptions));
    switch (stage) {
        case 0:
            zox_tst_waiting = "a mouse click to open the main menu";
            zox_tst_mouse((int2) { 100, 100 }, (frames / 4) % 2);
            if (!main_menu) {
                return 0;
            }
            break;
        case 1:
            zox_tst_mouse((int2) { 100, 100 }, 0);
            if (frames < 4) {
                return 0;
            }
            if (!zox_tst_menus_click(world, player, main_menu, &button_event_menu_options, "options")) {
                return 1;
            }
            break;
        case 2:
            zox_tst_waiting = "the options menu laid out (the same bounds 3 frames running)";
            if (!options || !zox_tst_ores_settled(world, canvas, options)) {
                return 0;
            }
            zox_tst_ores_check(world, canvas, options, zox_getv(canvas, LayoutSize));
            break;
        case 3:
        case 5: {
#ifdef zox_sdl
            const int2 size = sizes[(stage - 3) / 2];
            const entity app = zox_get_link(world, canvas, AppLink);
            zox_sdl_window_size(zox_getv(app, SDLWindow), size);
            on_window_resized(world, app, size, 0);
#else
            return 1;
#endif
            break;
        }
        case 4:
        case 6: {
            const int2 size = sizes[(stage - 4) / 2];
            zox_tst_waiting = "the canvas resized, the options laid out (the same bounds 3 frames running)";
            if (!int2_equals(zox_getv(canvas, LayoutSize), size) || !zox_tst_ores_settled(world, canvas, options)) {
                return 0;
            }
            zox_tst_ores_check(world, canvas, options, size);
            if (stage == 6) {
                zox_tst_mouse_end();
                return 1;
            }
            break;
        }
    }
    stage++;
    frames = 0;
    return 0;
}

void zox_tst_options_resize_check(ecs* world) {
    (void) world;
    zox_tst_mouse_end();
}
