static byte zox_tst_visual_tests_ready(ecs* world) {
    static entity canvas;
    static entity field;
    static entity window;
    static int step;
    zox_tst_progress(step);
    if (step == 0) {
        canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        const entity panel = spawn_menu_terminal(world, canvas);
        zox_link(world, panel, PlayerLink, dbg_player);
        field = zox_get_child_by_id(world, panel, zox_id(TextInput));
        input_field_set_focus(world, field);
        input_field_set_value(world, field, "/show-tests");
        zox_add(field, TextInputSubmitted);
        step++;
        return 0;
    }
    if (step == 1) {
        window = zox_get_child_by_id(world, canvas, zox_id(VisualTestsWindow));
        zox_tst_check(window && zox_get_link(world, window, TestsManagerLink) == main_app,
            "show-tests should open a window linked to the app");
        const entity first_tab = window ? zox_get_child_by_id_recursive(world, window, zox_id(TabButton)) : 0;
        const entity strip = first_tab ? zox_get_parent(world, first_tab) : 0;
        const entity categories[] = { zox_id(VisualTestUi2), zox_id(VisualTestUi3),
            zox_id(VisualTestWorld), zox_id(VisualTestStress) };
        entity tabs[visual_test_tab_count];
        const uint tabs_count = strip
            ? zox_get_children_by_id(world, strip, tabs, visual_test_tab_count, zox_id(TabButton)) : 0;
        zox_tst_check(tabs_count == visual_test_tab_count, "Tests should have four category tabs");
        for (uint i = 0; i < tabs_count; i++) {
            const int index = zox_getv(tabs[i], ChildIndex);
            const entity view = zox_getv(tabs[i], Target);
            const entity list = zox_get_link(world, view, ListUILink);
            entity rows[1];
            const uint count = list ? get_list_children_ordered(world, list, rows, 1) : 0;
            const entity target = count ? zox_get_link(world, rows[0], VisualTestLink) : 0;
            zox_tst_check(index >= 0 && index < visual_test_tab_count && target &&
                zox_has_id(target, categories[index]), "tab %i should contain its own category's tests", index);
        }
        const entity popup = zox_get_child_by_id(world, main_app, zox_id(TestPopup3));
        const entity npc = zox_get_child_by_id(world, main_app, zox_id(TestNpc));
        const entity stress = zox_get_child_by_id(world, main_app, zox_id(TestMassChunk3));
        zox_tst_check(popup && zox_has(popup, VisualTestUi3), "Popup3 should be registered as a 3D UI test");
        zox_tst_check(npc && zox_has(npc, VisualTestWorld), "NPC should be registered as a World test");
        zox_tst_check(stress && zox_has(stress, VisualTestStress), "Mass Spawn Chunk3 should be a Stress test");
        input_field_set_value(world, field, "/test npc");
        zox_add(field, TextInputSubmitted);
        const entity panel = zox_get_parent(world, field);
        zox_tst_check(strstr(zox_get(panel, TerminalHistory)->value, "This test needs a realm"),
            "running NPC from the menu should report its realm prerequisite");
        const entity test = zox_get_child_by_id(world, main_app, zox_id(TestSpawnText));
        zox_tst_check(test && zox_has(test, VisualTest), "app should register the Text visual test");
        const entity scrollview = window ? zox_get_link(world, window, ScrollviewLink) : 0;
        const entity list = scrollview ? zox_get_link(world, scrollview, ListUILink) : 0;
        entity button = 0;
        if (list && test) {
            iter rows = zox_children(world, list);
            while (zox_children_next(rows)) {
                for (int i = 0; i < rows.count; i++) {
                    if (zox_get_link(world, rows.entities[i], VisualTestLink) == test) {
                        button = rows.entities[i];
                        zox_children_end(rows);
                        break;
                    }
                }
                if (button) {
                    break;
                }
            }
        }
        zox_tst_check(button, "Text button should link to the app test entity");
        if (!button) {
            return 1;
        }
        on_click_visual_test(world, (ClickEventData) { .clicker = dbg_player, .clicked = button });
        const entity text = zox_get_child_by_id(world, canvas, zox_id(TestSpawnText));
        zox_tst_check(text && zox_getv(text, DestroyInTime) > 0, "Text button should spawn temporary text");
        input_field_set_value(world, field, "/test text");
        zox_add(field, TextInputSubmitted);
        step++;
        return 0;
    }
    if (step == 2) {
        zox_tst_check(!zox_get_child_by_id(world, canvas, zox_id(TestSpawnText)),
            "terminal should toggle off the same text sample");
        input_field_set_value(world, field, "/test text");
        zox_add(field, TextInputSubmitted);
        const entity text = zox_get_child_by_id(world, canvas, zox_id(TestSpawnText));
        zox_tst_check(text, "terminal should spawn the sample again");
        if (text) {
            zox_setv(text, DestroyInTime, 0.001);
        }
        step++;
        return 0;
    }
    if (zox_get_child_by_id(world, canvas, zox_id(TestSpawnText))) {
        return 0;
    }
    zox_tst_check(zox_valid(window), "expired test output should leave the Tests window open");
    return 1;
}
