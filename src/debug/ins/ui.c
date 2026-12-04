void zox_dbg_toggle_main_menu(ecs* world, ClickEventData data) {
    entity player = data.clicker;
    entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    entity main_menu = zox_get_child_by_id(
        world,
        canvas,
        zox_id(MenuMain));
    if (zox_valid(main_menu)) {
        close_ui_related_tooltip(world, main_menu);
        zox_delete(main_menu);
    } else {
        spawn_main_menu(
            world,
            player,
            game_name);
    }
}

#ifdef zox_debug
#define visual_spawn_tests(X) \
    X(TestMainMenu, VisualTestUi2, "main-menu", "Main Menu", zox_dbg_toggle_main_menu, 0) \
    X(TestDialogue, VisualTestUi2, "dialogue", "Dialogue", zox_tst_spawn_dialogue, 0) \
    X(TestCanvas, VisualTestUi2, "canvas", "Canvas", zox_dbg_spawn_canvas, 0) \
    X(TestElement2, VisualTestUi2, "element2", "Element2", zox_dbg_spawn_element, 0) \
    X(TestElementTransforms, VisualTestUi2, "element-transforms", "Elements Transforms", zox_dbg_spawn_element_transforms, 0) \
    X(TestElementCanvas, VisualTestUi2, "element-canvas", "Elements Canvas", zox_dbg_spawn_element_canvas, 0) \
    X(TestSpawnText, VisualTestUi2, "text", "Text", toggle_visual_test_text, 0) \
    X(TestBar2, VisualTestUi2, "bar2", "Bar2", zox_dbg_spawn_ui_bar, visual_test_camera) \
    X(TestWindowList, VisualTestUi2, "window-list", "Window List", zox_tst_spawn_window_list, 0) \
    X(TestRenderTexture, VisualTestUi2, "render-texture", "Render Texture", zox_tst_render_texture, visual_test_camera) \
    X(TestRenderCharacter, VisualTestUi2, "render-character", "Render Character", zox_tst_render_texture_character2, visual_test_character) \
    X(TestElement3, VisualTestUi3, "element3", "Element3", zox_dbg_spawn_element3, visual_test_camera) \
    X(TestElement3Corners, VisualTestUi3, "element3-corners", "Elements3 Corners", zox_dbg_spawn_element3_corners, visual_test_camera) \
    X(TestElement3Tree, VisualTestUi3, "element3-tree", "Elements3 Tree", zox_dbg_spawn_element3_tree, visual_test_camera) \
    X(TestLabel3, VisualTestUi3, "label3", "Label3", zox_dbg_spawn_label3, visual_test_camera) \
    X(TestPopup3, VisualTestUi3, "popup3", "Popup3", zox_dbg_spawn_popup3, visual_test_camera) \
    X(TestBar3, VisualTestUi3, "bar3", "Bar3", zox_dbg_spawn_bar3, visual_test_camera) \
    X(TestRealm, VisualTestWorld, "realm", "Realm", test_spawn_realm2, 0) \
    X(TestCube, VisualTestWorld, "cube", "Cube", zox_dbg_spawn_cube_ui, visual_test_camera) \
    X(TestCubeTextured, VisualTestWorld, "cube-textured", "Cube Textured", zox_dbg_spawn_cube_textured_ui, visual_test_camera) \
    X(TestVoxClone, VisualTestWorld, "vox-clone", "Vox Clone", zox_dbg_spawn_vox_mesh_clone2, visual_test_camera | visual_test_character) \
    X(TestItemMesh, VisualTestWorld, "item-mesh", "Item Mesh", zox_dbg_spawn_item_mesh2, visual_test_camera) \
    X(TestBlockVoxMesh, VisualTestWorld, "block-vox-mesh", "Block Vox Mesh", zox_dbg_spawn_block_vox_mesh2, visual_test_camera) \
    X(TestItemMeshes, VisualTestWorld, "item-meshes", "Item Meshes", zox_dbg_spawn_item_meshes_all2, visual_test_camera) \
    X(TestBlockVoxMeshes, VisualTestWorld, "block-vox-meshes", "Block Vox Meshes", zox_dbg_spawn_block_vox_meshes_all2, visual_test_camera) \
    X(TestParticles3, VisualTestWorld, "particles3", "Particles3", zox_dbg_spawn_particle_emitter, visual_test_camera) \
    X(TestCharacterParticles3, VisualTestWorld, "character-particles3", "Character Particles3", tst_spawn_character3_particles, visual_test_character) \
    X(TestChunk3, VisualTestWorld, "chunk3", "Spawn Chunk3", zox_dbg_spawn_chunk3_button, visual_test_camera) \
    X(TestChunk3Textured, VisualTestWorld, "chunk3-textured", "Spawn Chunk3 Textured", zox_dbg_spawn_chunk3_textured, visual_test_realm | visual_test_camera) \
    X(TestTerrain, VisualTestWorld, "terrain", "Terrain", test_spawn_terrain2, visual_test_realm) \
    X(TestTerrainStreamer, VisualTestWorld, "terrain-stream-point", "Terrain Stream Point", zox_dbg_spawn_streamer, visual_test_realm | visual_test_camera) \
    X(TestTilemap, VisualTestWorld, "tilemap", "Tilemap", zox_tst_spawn_tilemap_ui, visual_test_realm) \
    X(TestBlockPickup, VisualTestWorld, "block-pickup", "Block Pickup", zox_tst_spawn_item_block, visual_test_realm | visual_test_character) \
    X(TestItemPickup, VisualTestWorld, "item-pickup", "Item Pickup", zox_tst_spawn_item_pickup2, visual_test_realm | visual_test_camera) \
    X(TestNpc, VisualTestWorld, "npc", "NPC", zox_tst_spawn_character3_npc, visual_test_realm | visual_test_character) \
    X(TestSkeletonNpc, VisualTestWorld, "skeleton-npc", "Skeleton NPC", zox_tst_spawn_character3_npc_skeleton, visual_test_realm | visual_test_character) \
    X(TestQuestGiver, VisualTestWorld, "quest-giver", "Quest Giver", zox_tst_spawn_quest_giver_npc, visual_test_realm | visual_test_character) \
    X(TestPlayerDeath, VisualTestWorld, "death", "Death", zox_tst_player_character_death, visual_test_character) \
    X(TestMassChunk3, VisualTestStress, "mass-chunk3", "Mass Spawn Chunk3", zox_dbg_spawn_chunk3_mass, visual_test_camera)

enum {
    visual_test_realm = 1,
    visual_test_character = 2,
    visual_test_camera = 4,
    visual_test_tab_count = 4
};

zox_tag(VisualTest);
zox_tag(VisualTestUi2);
zox_tag(VisualTestUi3);
zox_tag(VisualTestWorld);
zox_tag(VisualTestStress);
zoxc_byte(VisualTestRequirements);
zox_tag(VisualTestsWindow);
zox_tag(TestsManagerLink);
zox_tag(VisualTestLink);
zox_tag(VisualTestPlayer);
zox_tag(ShowVisualTests);
zox_tag(RunVisualTest);
zoxc_fixed_string(VisualTestLabel, 64);
#define declare_visual_test(tag, category, name, label, action, requirements) zox_tag(tag);
visual_spawn_tests(declare_visual_test)
#undef declare_visual_test

static const char* visual_test_unavailable(ecs* world, entity test, entity player) {
    const byte needs = zox_getv(test, VisualTestRequirements);
    if (needs & visual_test_realm) {
        const entity game = zox_get_link(world, player, GameLink);
        if (!game || !zox_valid(zox_get_link(world, game, RealmLink))) {
            return "This test needs a realm";
        }
    }
    if ((needs & visual_test_character) && !zox_valid(zox_get_link(world, player, CharacterLink))) {
        return "This test needs a player character";
    }
    if ((needs & visual_test_camera) && !zox_valid(zox_get_link(world, player, CameraLink))) {
        return "This test needs a player camera";
    }
    return NULL;
}

static void run_visual_test(ecs* world, entity test, entity player) {
    if (zox_valid(test) && zox_valid(player)) {
        zox_link(world, test, VisualTestPlayer, player);
        zox_add(test, Run);
    }
}

static void toggle_visual_test_text(ecs* world, ClickEventData data) {
    const entity canvas = zox_get_link(world, data.clicker, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    const entity previous = zox_get_child_by_id(world, canvas, zox_id(TestSpawnText));
    if (previous) {
        zox_delete(previous);
        return;
    }
    const entity text = spawn_debug_text_sample(world, canvas);
    zox_add(text, TestSpawnText);
    zox_setv(text, DestroyInTime, 15);
}

static void visual_test_run_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity test = it->entities[i];
        const entity player = zox_get_link(world, test, VisualTestPlayer);
        zox_remove(test, Run);
        if (!zox_valid(player)) {
            continue;
        }
        zox_unlink(world, test, VisualTestPlayer, player);
        const ClickEventData data = { .clicker = player, .clicked = test };
#define run_visual_action(tag, category, name, label, action, requirements) \
        if (zox_has(test, tag)) { action(world, data); continue; }
        visual_spawn_tests(run_visual_action)
#undef run_visual_action
    }
}

static entity link_visual_tests_manager(ecs* world, entity source) {
    if (!zox_valid(main_app)) {
        return 0;
    }
    if (zox_get_link(world, source, TestsManagerLink) != main_app) {
        zox_link(world, source, TestsManagerLink, main_app);
    }
    return main_app;
}

static void on_click_visual_test(ecs* world, ClickEventData click) {
    const entity test = zox_get_link(world, click.clicked, VisualTestLink);
    if (!zox_valid(test) || !zox_valid(click.clicker)) {
        return;
    }
    const char* unavailable = visual_test_unavailable(world, test, click.clicker);
    if (unavailable) {
        game_log(world, click.clicker, unavailable);
        return;
    }
    run_visual_test(world, test, click.clicker);
}

static entity spawn_visual_tests_window(ecs* world, entity player, entity manager) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity category_ids[visual_test_tab_count] = {
        zox_id(VisualTestUi2), zox_id(VisualTestUi3), zox_id(VisualTestWorld), zox_id(VisualTestStress)
    };
    const char* names[visual_test_tab_count] = { "2D UI", "3D UI", "World", "Stress" };
    byte counts[visual_test_tab_count] = { 0 };
    SpawnListElement elements[visual_test_tab_count][zox_max_test_uis];
    entity tests[visual_test_tab_count][zox_max_test_uis], buttons[visual_test_tab_count][zox_max_test_uis];
    SpawnListElement* tab_elements[visual_test_tab_count];
    entity* tab_buttons[visual_test_tab_count];
    for (int tab = 0; tab < visual_test_tab_count; tab++) {
        tab_elements[tab] = elements[tab];
        tab_buttons[tab] = buttons[tab];
    }
    iter children = zox_children(world, manager);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity test = children.entities[i];
            if (!zox_has(test, VisualTest)) {
                continue;
            }
            for (int tab = 0; tab < visual_test_tab_count; tab++) {
                if (counts[tab] >= zox_max_test_uis || !zox_has_id(test, category_ids[tab])) {
                    continue;
                }
                const byte row = counts[tab]++;
                tests[tab][row] = test;
                elements[tab][row] = (SpawnListElement) {
                    .text = zox_get(test, VisualTestLabel)->value,
                    .on_click = { on_click_visual_test },
                };
                break;
            }
        }
    }
    const entity2 window = spawn_window_tabs(world, prefab_window, canvas, "Tests", 6 * ui_scale, 4 * ui_scale,
        (ClickEvent) { NULL }, zox_alignment_centre, dbg_ui_alignment, byte2_single(2 * ui_scale),
        visual_test_tab_count, names, tab_elements, counts, 6, 0, (ClickEvent) { NULL }, tab_buttons);
    if (window.x) {
        zox_add(window.x, VisualTestsWindow);
        zox_link(world, window.x, TestsManagerLink, manager);
        for (int tab = 0; tab < visual_test_tab_count; tab++) {
            for (int row = 0; row < counts[tab]; row++) {
                zox_link(world, buttons[tab][row], VisualTestLink, tests[tab][row]);
            }
        }
    }
    return window.x;
}

void toggle_visual_tests(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    const entity window = zox_get_child_by_id(world, canvas, zox_id(VisualTestsWindow));
    if (window) {
        zox_delete(window);
        return;
    }
    const entity manager = link_visual_tests_manager(world, canvas);
    if (manager) {
        spawn_visual_tests_window(world, player, manager);
    }
}

static void zox_dbg_test_window_uis(ecs* world, int32_t keycode) {
    if (keycode == zox_key_j && zox_valid(dbg_player) && !player_terminal_open(world, dbg_player)) {
        toggle_visual_tests(world, dbg_player);
    }
}

static void visual_tests_app_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity app = it->entities[i];
#define spawn_visual_test(tag, category, name, label, action, requirements) { \
            const entity test = zox_new(); \
            zox_set_parent(world, test, app); \
            set_ZoxName(world, test, name); \
            set_VisualTestLabel(world, test, label); \
            zox_add(test, VisualTest); \
            zox_add(test, category); \
            zox_setv(test, VisualTestRequirements, requirements); \
            zox_add(test, tag); \
        }
        visual_spawn_tests(spawn_visual_test)
#undef spawn_visual_test
        const entity show = spawn_arg(world, app, "show-tests");
        zox_add(show, ShowVisualTests);
        const entity run = spawn_arg(world, app, "test");
        zox_add(run, RunVisualTest);
        set_ArgUsage(world, run, "/test <name>");
    }
}

static void visual_tests_arg_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        const entity arg = zox_get_link(world, request, ArgLink);
        if (!arg || (!zox_has(arg, ShowVisualTests) && !zox_has(arg, RunVisualTest))) {
            continue;
        }
        const entity panel = zox_get_link(world, request, ArgReplyLink);
        const entity player = panel ? zox_get_link(world, panel, PlayerLink) : 0;
        const entity manager = player ? link_visual_tests_manager(world, panel) : 0;
        if (!manager) {
            finish_arg(world, request, "Visual tests are unavailable");
            continue;
        }
        if (zox_has(arg, ShowVisualTests)) {
            const entity canvas = zox_get_link(world, player, CanvasLink);
            if (!canvas) {
                finish_arg(world, request, "Player canvas unavailable");
                continue;
            }
            if (!zox_get_child_by_id(world, canvas, zox_id(VisualTestsWindow))) {
                spawn_visual_tests_window(world, player, manager);
            }
            finish_arg(world, request, "Opened Tests");
            continue;
        }
        const char* name = zox_get(request, ArgText)->value;
        entity test = 0;
        iter children = zox_children(world, manager);
        while (zox_children_next(children)) {
            for (int j = 0; j < children.count; j++) {
                const entity candidate = children.entities[j];
                if (zox_has(candidate, VisualTest) && !strcmp(name, zox_get(candidate, ZoxName)->value)) {
                    test = candidate;
                    zox_children_end(children);
                    break;
                }
            }
            if (test) {
                break;
            }
        }
        if (!test) {
            finish_arg(world, request, "Use /show-tests to browse visual tests");
            continue;
        }
        const char* unavailable = visual_test_unavailable(world, test, player);
        if (unavailable) {
            finish_arg(world, request, unavailable);
            continue;
        }
        run_visual_test(world, test, player);
        finish_arg(world, request, "Ran visual test");
    }
}

static void register_visual_tests(ecs* world) {
    zoxd_nf_tag(VisualTest);
    zoxd_nf_tag(VisualTestUi2);
    zoxd_nf_tag(VisualTestUi3);
    zoxd_nf_tag(VisualTestWorld);
    zoxd_nf_tag(VisualTestStress);
    zoxd_byte(VisualTestRequirements);
    zoxd_nf_tag(VisualTestsWindow);
    zoxd_nf_link(TestsManagerLink);
    zoxd_nf_link(VisualTestLink);
    zoxd_tag(VisualTestPlayer);
    zoxd_nf_tag(ShowVisualTests);
    zoxd_nf_tag(RunVisualTest);
    zoxd_fixed_string(VisualTestLabel);
#define register_visual_test(tag, category, name, label, action, requirements) zoxd_nf_tag(tag);
    visual_spawn_tests(register_visual_test)
#undef register_visual_test
    zox_on_add(visual_test_run_event, [none] core.Run, [none] debug.VisualTest);
    zox_on_add(visual_tests_app_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(visual_tests_arg_event, [none] args.ArgInvoke);
}

#undef visual_spawn_tests
#endif
