// tst: window_past_edge, a floating window drags past its canvas's edges, as a desktop's windows: its header stays on
//  (its top edge at most the canvas's top), bound_parent_keep of it at the sides and bottom (layouts/fun/limits.c)
//  - its header dragged far right, then far up, then far down (within a pixel: half a canvas rounds)

static const int2 zox_tst_past_edge_drags[] = { { 2000, 0 }, { 0, 2000 }, { 0, -4000 } };

static byte zox_tst_window_past_edge_ready(ecs* world) {
    static int step;
    static entity canvas, window, header;
    static int2 before;
    zox_tst_progress(step);
    if (step == 0) {
        zox_tst_waiting = "the fixture canvas";
        canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        window = spawn_window_list_at(world, prefab_window, canvas, int2_zero, (int2) { 220, 160 },
            zox_alignment_left, float2_half, "Edge", 18, 12, byte2_single(2), 6, 1,
            (ClickEvent) { button_event_close_window }).x;
        step++;
        return 0;
    }
    if (step == 1) {
        zox_tst_waiting = "the window's header";
        header = zox_get_child_by_id(world, window, zox_id(Header));
        if (!header) {
            return 0;
        }
        step++;
    }
    const int drag = (step - 2) / 2;
    if (drag >= 3) {
        return 1;
    }
    if (step % 2 == 0) {
        before = zox_getv(window, LayoutPosition);
        zox_setv(header, DraggingDelta, zox_tst_past_edge_drags[drag]);
        zox_setv(header, DraggableState, 1);
        step++;
        return 0;
    }
    zox_tst_waiting = "the window dragged";
    const int2 position = zox_getv(window, LayoutPosition);
    if (int2_equals(position, before)) {
        return 0;
    }
    zox_setv(header, DraggableState, 0);
    zox_setv(header, DraggingDelta, int2_zero);
    const int2 half = int2_half(zox_getv(canvas, LayoutSize));
    const int2 size = zox_getv(window, LayoutSize);
    if (drag == 0) {
        zox_tst_check(position.x + size.x / 2 > half.x, "dragged right, the window stopped on the canvas (x [%i])", position.x);
        zox_tst_check(abs(position.x - size.x / 2 - (half.x - bound_parent_keep)) <= 1, "dragged right, its left edge is [%i], not [%i]",
            position.x - size.x / 2, half.x - bound_parent_keep);
    } else if (drag == 1) {
        zox_tst_check(abs(position.y + size.y / 2 - half.y) <= 1, "dragged up, its top is [%i], not the canvas's [%i]", position.y + size.y / 2, half.y);
    } else {
        zox_tst_check(position.y - size.y / 2 < -half.y, "dragged down, the window stopped on the canvas (y [%i])", position.y);
        zox_tst_check(abs(position.y + size.y / 2 - (-half.y + bound_parent_keep)) <= 1, "dragged down, its top is [%i], not [%i]",
            position.y + size.y / 2, -half.y + bound_parent_keep);
    }
    step++;
    return 0;
}
