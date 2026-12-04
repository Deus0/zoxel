// tst: dialogue_resize, a dialogue window resized keeps its speech inside it (eve/layout.c dialogue_ui_layout_event)
//  - a dialogue window on the fixture canvas, a long line said in it (a speech node of its own, typed out whole)
//  - its right side dragged in: the text's box fits its body inside its margins, the line wrapped again to it (no
//      line past the box but a word too long for it), drawn inside the body
//  - before: the text kept its spawn place and wrap, it ran past the window's right edge
//  - run: bash bsh/tst.sh dialogue_resize
static const char* zox_tst_dresize_line = "Greetings traveller, the road north is long and the hills are full of "
    "slimes, take care as you go and come back when you are done";

static entity zox_tst_dresize_handle(ecs* world, entity window, float2 anchor) {
    iter it = zox_children(world, window);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], WindowResizeHandle) && float2_equals(zox_getv(it.entities[i], Anchor), anchor)) {
                zox_children_end(it);
                return it.entities[i];
            }
        }
    }
    return 0;
}

// its lines wider than columns that could have wrapped (a space in them: one long word can't), from its TargetText
//  (TextData holds glyph codes)
static int zox_tst_dresize_overflows(const char* text, int columns) {
    int overflows = 0, line = 0;
    byte space = 0;
    for (int i = 0; text && text[i]; i++) {
        if (text[i] == '\n') {
            line = 0;
            space = 0;
            continue;
        }
        line++;
        space |= text[i] == ' ';
        overflows += line == columns + 1 && space;
    }
    return overflows;
}

static byte zox_tst_dialogue_resize_ready(ecs* world) {
    static int step, frames;
    static entity canvas, window, text, handle;
    static int2 before;
    zox_tst_progress(step * 1000 + frames);
    frames++;
    switch (step) {
        case 0:
            zox_tst_waiting = "the fixture canvas";
            canvas = zox_tst_ui_fixture_canvas(world);
            if (!canvas) {
                return 0;
            }
            window = spawn_dialogue_ui(world, canvas, 0, 0);
            break;
        case 1: {
            zox_tst_waiting = "the dialogue's text and resize handle";
            text = zox_get_link(world, window, DialogueLabel);
            handle = zox_tst_dresize_handle(world, window, (float2) { 1, 0.5f });
            if (!zox_valid(text) || !handle) {
                return 0;
            }
            // a speech node of its own, its line said whole
            const entity node = zox_new();
            zox_add(node, SpeechNode);
            set_DialogueText(world, node, zox_tst_dresize_line);
            const entity process = zox_new();
            zox_set_link(world, process, CurrentNodeLink, node);
            zox_set_link(world, window, DialogueProcess, process);
            char wrapped[512];
            dialogue_text_wrap(world, text, zox_tst_dresize_line, wrapped, sizeof(wrapped));
            set_TargetText(world, text, wrapped);
            zox_muter(text, TextData, data);
            set_zext_cut(data, wrapped, strlen(wrapped));
            zox_add(text, Refresh);
            break;
        }
        case 2:
            zox_tst_waiting = "a few frames";
            if (frames < 4) {
                return 0;
            }
            before = zox_getv(window, LayoutSize);
            zox_setv(handle, DraggingDelta, ((int2) { -before.x / 2, 0 }));
            zox_setv(handle, DraggableState, 1);
            break;
        case 3:
            zox_tst_waiting = "the window narrowed";
            zox_setv(handle, DraggableState, 0);
            zox_setv(handle, DraggingDelta, int2_zero);
            if (zox_getv(window, LayoutSize).x == before.x) {
                return 0;
            }
            break;
        case 4: {
            zox_tst_waiting = "the resized text and body to finish laying out";
            const entity body = zox_get_child_by_id(world, window, zox_id(WindowBody));
            const int2 body_size = zox_getv(body, LayoutSize);
            const int2 box = zox_getv(text, LayoutSize);
            const int margin = dialogue_text_margin * ui_scale;     // as its spawn's, ui_scale a float
            const int columns = text_columns(world, text);
            const char* said = zox_getv(text, TargetText);
            const int overflows = zox_tst_dresize_overflows(said, columns);
            CanvasViewport viewport;
            byte inside = 0;
            if (get_canvas_viewport(world, canvas, &viewport)) {
                const int4 t = get_element_pointer_bounds(world, &viewport, text, zox_getv(text, Position2), box);
                const int4 b = get_element_pointer_bounds(world, &viewport, body, zox_getv(body, Position2), body_size);
                inside = t.x >= b.x && t.y <= b.y && t.z >= b.z && t.w <= b.w;
            }
            if (box.x != body_size.x - 2 * margin || box.y != body_size.y - 2 * margin || !said || !said[0] ||
                overflows || !inside) {
                return 0;
            }
            zox_tst_check(box.x == body_size.x - 2 * margin && box.y == body_size.y - 2 * margin,
                "the text's box [%ix%i] doesn't fit the [%ix%i] body inside its margins", box.x, box.y, body_size.x,
                body_size.y);
            zox_tst_check(said[0] && !overflows, "[%i] lines run past the [%i] characters its box fits: [%s]", overflows,
                columns, said);
            if (get_canvas_viewport(world, canvas, &viewport)) {
                const int4 t = get_element_pointer_bounds(world, &viewport, text, zox_getv(text, Position2), box);
                const int4 b = get_element_pointer_bounds(world, &viewport, body, zox_getv(body, Position2), body_size);
                zox_tst_check(t.x >= b.x && t.y <= b.y && t.z >= b.z && t.w <= b.w,
                    "the text [%i %i %i %i] isn't inside its body [%i %i %i %i]", t.x, t.y, t.z, t.w, b.x, b.y, b.z, b.w);
            }
            return 1;
        }
    }
    step++;
    frames = 0;
    return 0;
}
