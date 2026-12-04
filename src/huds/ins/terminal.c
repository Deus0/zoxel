static inline byte player_terminal_open(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity panel = canvas ? zox_get_child_by_id(world, canvas, zox_id(MenuTerminal)) : 0;
    return panel && (!zox_getv(panel, RenderDisabled) || zox_has(panel, TerminalJustClosed));
}

enum {
    terminal_margin = 12,
    terminal_handle_height = 6,
    terminal_log_top = 8,
    terminal_log_bottom = 36,
    terminal_font_size = 12,
    terminal_log_padding = 4
};

static inline int2 terminal_log_size(int2 size) {
    return (int2) { size.x - 12, int_max(0, size.y - terminal_log_top - terminal_log_bottom) };
}

static inline entity terminal_history_label(ecs* world, entity panel) {
    const entity log = zox_get_child_by_id(world, panel, zox_id(TerminalLog));
    return log ? zox_get_child_by_id(world, log, zox_id(Text)) : 0;
}

static void terminal_capture_mouse(ecs* world, entity panel, entity player) {
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    if (mouse && zox_has(mouse, MouseLock)) {
        zox_setv(panel, TerminalMouseLock, zox_getv(mouse, MouseLock));
        zox_setv(mouse, MouseLock, 0);
    }
}

static void terminal_restore_mouse(ecs* world, entity panel, entity player) {
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    if (mouse && zox_has(mouse, MouseLock)) {
        zox_setv(mouse, MouseLock, zox_getv(panel, TerminalMouseLock));
    }
}

entity spawn_menu_terminal(ecs* world, entity canvas) {
    if (!zox_valid(canvas) || !zox_has(canvas, Canvas)) {
        return 0;
    }
    const int2 canvas_size = zox_getv(canvas, LayoutSize);
    const int2 size = { int_max(64, canvas_size.x - 24),
        int_min(144, int_max(80, canvas_size.y - 2 * terminal_margin - terminal_handle_height)) };
    const byte layer = get_game_overlay_layer();
    const entity panel = spawn_uic(world, prefab_menu_terminal, canvas, (float2) { 0.5f, 1 },
        (int2) { 0, -size.y / 2 - terminal_margin }, size, size, header_fill, header_outline);
    zox_setv(panel, Layer, layer);
    if (zox_valid(main_app)) {
        zox_link(world, panel, ArgManagerLink, main_app);
    }
    zox_set(panel, TerminalHistory, { 0 });
    zox_setv(panel, TerminalScroll, 0);
    zox_setv(panel, TerminalMouseLock, 0);
    const entity2 field = spawn_button(world, prefab_button, panel, "",
        (int2) { 0, 17 }, (int2) { size.x - 12, 24 }, (float2) { 0.5f, 0 },
        zox_alignment_left, 12, byte2_single(4),
        button_fill, button_outline, button_font_fill, button_font_outline);
    zox_add(field.x, TextLabel);
    zox_add(field.x, TextInput);
    zox_add(field.x, Mask);
    zox_add(field.x, TextInputSubmit);
    zox_setv(field.x, ClickEvent, &on_click_input_field);
    zox_setv(field.x, Layer, layer + 1);
    zox_setv(field.y, Layer, layer + 2);
    zox_setv(field.y, Anchor, ((float2) { 0, 0.5f }));
    zox_setv(field.y, LayoutPosition, ((int2) { 4, 0 }));
    const int2 log_size = terminal_log_size(size);
    const entity log = spawn_layout2(world, prefab_layout2, panel, (int2) { 0, -terminal_log_top - log_size.y / 2 },
        log_size, (float2) { 0.5f, 1 }, layer + 1);
    zox_add(log, TerminalLog);
    zox_add(log, Mask);
    const entity output = spawn_text(world, prefab_text, log, int2_zero, (float2) { 0, 1 },
        terminal_font_size, zox_alignment_top_left, byte2_single(terminal_log_padding), "", header_font_fill, header_font_outline);
    zox_setv(output, Layer, layer + 1);

    const color grip = { 86, 94, 105, 255 };
    const entity handle = spawn_handle(world, prefab_handle, panel, size, (int2) { 0, -terminal_handle_height / 2 },
        (int2) { size.x, terminal_handle_height }, (float2) { 0.5f, 0 }, grip, grip, 1);
    zox_add(handle, DragResizes);
    zox_link(world, handle, DraggedLink, panel);
    zox_setv(handle, Layer, layer + 2);
    return panel;
}

static void terminal_show_history(ecs* world, entity panel, int offset) {
    const char* history = zox_get(panel, TerminalHistory)->value;
    int lines = history[0] ? 1 : 0;
    for (const char* c = history; *c; c++) {
        lines += *c == '\n';
    }
    const int height = terminal_log_size(zox_getv(panel, LayoutSize)).y;
    const int visible = int_max(1, (height - 2 * terminal_log_padding + default_line_padding) /
        (terminal_font_size + default_line_padding));
    offset = int_max(0, int_min(offset, lines - visible));
    zox_setv(panel, TerminalScroll, offset);
    int skip = int_max(0, lines - visible - offset);
    const char* start = history;
    while (skip--) {
        start = strchr(start, '\n') + 1;
    }
    const char* end = start;
    for (int row = 0; row < visible && *end; row++) {
        const char* newline = strchr(end, '\n');
        if (!newline) {
            end += strlen(end);
            break;
        }
        end = row + 1 == visible ? newline : newline + 1;
    }
    char view[sizeof(((TerminalHistory*) 0)->value)];
    snprintf(view, sizeof(view), "%.*s", (int) (end - start), start);
    const entity output = terminal_history_label(world, panel);
    if (output) {
        set_entity_text(world, output, view);
    }
}

static void terminal_resize_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity panel = it->entities[i];
        const entity canvas = zox_get_parent(world, panel);
        const entity log = zox_get_child_by_id(world, panel, zox_id(TerminalLog));
        if (!canvas || !log) {
            continue;
        }
        int2 size = zox_getv(panel, LayoutSize);
        const int max_height = int_max(80, zox_getv(canvas, LayoutSize).y - 2 * terminal_margin - terminal_handle_height);
        size.y = int_min(size.y, max_height);
        zox_setv(panel, LayoutSize, size);
        zox_setv(panel, LayoutPosition, ((int2) { 0, -size.y / 2 - terminal_margin }));
        zox_add(panel, LayoutSizeDirty);
        const int2 log_size = terminal_log_size(size);
        zox_setv(log, LayoutSize, log_size);
        zox_setv(log, LayoutPosition, ((int2) { 0, -terminal_log_top - log_size.y / 2 }));
        zox_add(log, LayoutSizeDirty);
        terminal_show_history(world, panel, zox_getv(panel, TerminalScroll));
    }
}

static void terminal_output(ecs* world, entity panel, const char* text) {
    zox_muter(panel, TerminalHistory, history);
    const size_t length = strlen(text);
    if (length >= sizeof(history->value)) {
        return;
    }
    size_t used = strlen(history->value);
    while (used + length + 2 > sizeof(history->value)) {
        const char* next = strchr(history->value, '\n');
        if (!next) {
            history->value[0] = 0;
            used = 0;
            break;
        }
        const size_t drop = next + 1 - history->value;
        memmove(history->value, next + 1, used - drop + 1);
        used -= drop;
    }
    snprintf(history->value + used, sizeof(history->value) - used, "%s%s", used ? "\n" : "", text);
    terminal_show_history(world, panel, 0);
}

static void terminal_dispatch(ecs* world, entity panel, char* line) {
    if (*line != '/') {
        terminal_output(world, panel, line);
        return;
    }
    const entity manager = zox_get_link(world, panel, ArgManagerLink);
    if (!manager) {
        terminal_output(world, panel, "Commands are unavailable");
        return;
    }
    char* name = line + 1;
    char* argument = name + strcspn(name, " \t");
    if (*argument) {
        *argument++ = 0;
        argument += strspn(argument, " \t");
    }
    const byte setting = !strcmp(name, "set");
    if (setting) {
        name = argument;
        argument = name + strcspn(name, " \t");
        if (*argument) {
            *argument++ = 0;
            argument += strspn(argument, " \t");
        }
        if (!*name || !*argument) {
            terminal_output(world, panel, "Usage: /set <setting> <value>");
            return;
        }
    }
    argument[strcspn(argument, "\r\n")] = 0;
    size_t length = strlen(argument);
    while (length && (argument[length - 1] == ' ' || argument[length - 1] == '\t')) {
        argument[--length] = 0;
    }
    const entity arg = find_arg(world, manager, name);
    if (arg && setting == zox_has(arg, SetSetting)) {
        invoke_arg(world, arg, panel, argument);
    } else {
        terminal_output(world, panel, setting ? "Unknown setting. Type /help" : "Unknown command. Type /help");
    }
}

static void terminal_arg_result_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        const entity panel = zox_get_link(world, request, ArgReplyLink);
        if (panel && zox_has(panel, MenuTerminal)) {
            terminal_output(world, panel, zox_get(request, ArgResult)->value);
        }
        zox_delete(request);
    }
}

static void terminal_submit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity field = it->entities[i];
        const entity panel = zox_get_parent(world, field);
        zox_remove(field, TextInputSubmitted);
        if (!zox_valid(panel) || !zox_has(panel, MenuTerminal)) {
            continue;
        }
        char* line = input_field_value(world, field);
        if (line[0]) {
            if (line[0] == '/') {
                terminal_output(world, panel, line);
            }
            terminal_dispatch(world, panel, line);
            input_field_set_value(world, field, "");
        }
        free(line);
    }
}
