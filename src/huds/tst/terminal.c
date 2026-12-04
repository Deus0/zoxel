static byte zox_tst_terminal_ready(ecs* world) {
    static entity field;
    static entity output;
    static entity panel;
    static float original;
    static int step;
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    const entity fog = zox_valid(main_app)
        ? zox_get_child_by_id(world, main_app, zox_id(SettingFog)) : 0;
    if (!canvas || !fog) {
        return 0;
    }

    if (step == 0 && zox_settings_is_from_args("Fog")) {
        zox_tst_check(fabsf(zox_getv(fog, SettingFloat) - fog_density / fog_settings_mul) < 0.0001f,
            "startup Fog should seed the setting observed by the terminal");
    }
    if (step == 0) {
        const entity arg = find_arg(world, main_app, "fog");
        zox_tst_check(arg && zox_get_link(world, arg, SettingLink) == fog,
            "app should register fog linked to the Fog setting");
        panel = spawn_menu_terminal(world, canvas);
        zox_tst_check(zox_get_link(world, panel, ArgManagerLink) == main_app, "terminal should link to the app");
        field = zox_get_child_by_id(world, panel, zox_id(TextInput));
        output = terminal_history_label(world, panel);
        original = zox_getv(fog, SettingFloat);
        input_field_set_focus(world, field);
        input_field_set_value(world, field, "/set fog 2");
        zox_add(field, TextInputSubmitted);
        step++;
        return 0;
    }
    if (step == 1) {
        zox_tst_check(zox_getv(fog, SettingFloat) == original, "invalid Fog value should be rejected");
        zox_tst_check(strstr(zox_get(panel, TerminalHistory)->value, "Value outside setting bounds"),
            "invalid Fog value should leave feedback");
        input_field_set_value(world, field, "/set fog 0.3");
        zox_add(field, TextInputSubmitted);
        step++;
        return 0;
    }
    if (step == 2) {
        zox_tst_check(fabsf(zox_getv(fog, SettingFloat) - 0.3f) < 0.0001f,
            "terminal should update the linked Fog setting");
        zox_tst_check(fabsf(fog_density - 0.3f * fog_settings_mul) < 0.0001f,
            "rendering should apply Fog through its settings observer");
        const entity second = spawn_menu_terminal(world, canvas);
        const entity second_field = zox_get_child_by_id(world, second, zox_id(TextInput));
        input_field_set_focus(world, second_field);
        input_field_set_value(world, second_field, "/help");
        zox_add(second_field, TextInputSubmitted);
        const char* help = zox_get(second, TerminalHistory)->value;
        zox_tst_check(strstr(help, "/help") && strstr(help, "/set fog <value>") &&
            strstr(help, "/set grass-animation <value>") && strstr(help, "/toggle <setting>"),
            "help should list automatically registered setting commands in the submitting terminal");
        const entity music = zox_get_child_by_id(world, main_app, zox_id(SettingMusic));
        input_field_set_value(world, second_field, "/set music 0.4");
        zox_add(second_field, TextInputSubmitted);
        zox_tst_check(music && fabsf(zox_getv(music, SettingFloat) - 0.4f) < 0.0001f,
            "generic set should update Music through its automatically registered arg");
        const entity grass = zox_get_child_by_id(world, main_app, zox_id(SettingGrassAnimation));
        const byte old_grass = zox_getv(grass, SettingByte);
        input_field_set_value(world, second_field, "/toggle grass-animation");
        zox_add(second_field, TextInputSubmitted);
        zox_tst_check(zox_getv(grass, SettingByte) == !old_grass && zox_grass_animation == !old_grass,
            "toggle should flip the byte setting and apply it through the rendering observer");
        input_field_set_value(world, second_field, "/toggle grass-animation");
        zox_add(second_field, TextInputSubmitted);
        zox_tst_check(zox_getv(grass, SettingByte) == old_grass && zox_grass_animation == old_grass,
            "a second toggle should restore the original setting");
        input_field_set_value(world, second_field, "/toggle downscale");
        zox_add(second_field, TextInputSubmitted);
        zox_tst_check(strstr(zox_get(second, TerminalHistory)->value, "This setting takes a value"),
            "toggle should reject byte sliders");
        zox_tst_check(!strstr(zox_get(panel, TerminalHistory)->value, "/help"),
            "help should stay in the submitting terminal");
        terminal_output(world, panel, "Earlier line");
        terminal_output(world, panel, "Latest line");
        terminal_show_history(world, panel, 1);
        char* reply = get_zext_text(zox_get(output, TextData));
        zox_tst_check(reply && !strstr(reply, "Latest line") && strstr(reply, "/set fog 2"),
            "scrolling up should reveal older output");
        free(reply);
        step++;
        return 0;
    }
    FILE* file = fopen(get_settings_file(settings_game_name), "r");
    if (!file) {
        return 0;
    }
    byte saved = 0;
    char line[128];
    while (fgets(line, sizeof(line), file)) {
        if (!strcmp(line, "Fog:float:0.3\n")) {
            saved = 1;
            break;
        }
    }
    fclose(file);
    if (saved) {
        zox_tst_check(saved, "terminal Fog value should be persisted");
    }
    return saved;
}

static byte zox_tst_terminal_resize_ready(ecs* world) {
    static entity panel, handle;
    static int2 before;
    static int step;
    if (!step) {
        const entity canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        panel = spawn_menu_terminal(world, canvas);
        handle = zox_get_child_by_id(world, panel, zox_id(DragResizes));
        zox_tst_check(handle && zox_get_link(world, handle, DraggedLink) == panel,
            "the bottom grip should resize the terminal");
        if (!handle) {
            return 1;
        }
        terminal_output(world, panel, "one\ntwo\nthree\nfour\nfive\nsix");
        before = zox_getv(panel, LayoutSize);
        zox_setv(handle, DraggableState, 1);
        zox_setv(handle, DraggingDelta, ((int2) { 0, 60 }));
        step++;
        return 0;
    }
    const int2 size = zox_getv(panel, LayoutSize);
    if (size.y == before.y) {
        zox_tst_waiting = "the terminal's resize drag";
        return 0;
    }
    zox_setv(handle, DraggableState, 0);
    zox_setv(handle, DraggingDelta, int2_zero);
    zox_tst_check(size.x == before.x && size.y == int_max(80, before.y - 60),
        "dragging the bottom grip should change only the height");
    zox_tst_check(zox_getv(panel, LayoutPosition).y + size.y / 2 == -terminal_margin,
        "the upper edge should stay anchored");
    const entity log = zox_get_child_by_id(world, panel, zox_id(TerminalLog));
    const entity field = zox_get_child_by_id(world, panel, zox_id(TextInput));
    const int bottom = size.y + zox_getv(log, LayoutPosition).y - zox_getv(log, LayoutSize).y / 2;
    const int top = zox_getv(field, LayoutPosition).y + zox_getv(field, LayoutSize).y / 2;
    zox_tst_check(zox_has(log, Mask) && bottom > top, "the clipped log viewport should end above the input field");
    char* history = get_zext_text(zox_get(terminal_history_label(world, panel), TextData));
    zox_tst_check(history && !strstr(history, "four") && strstr(history, "six"),
        "shrinking the panel should keep only the newest rows that fit");
    free(history);
    return 1;
}
