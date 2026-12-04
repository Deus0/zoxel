static byte zox_tst_gizmo_settings_ready(ecs* world) {
    static entity chunk, character, vode, late_chunk;
    static entity chunk_lines, character_lines, vode_lines;
    static int step;
    if (step == 1) {
        chunk_lines = zox_get_child_by_id(world, chunk, zox_id(BoundsDebugger));
        character_lines = zox_get_child_by_id(world, character, zox_id(BoundsDebugger));
        vode_lines = zox_get_child_by_id(world, vode, zox_id(BoundsDebugger));
        zox_tst_check(chunk_lines && character_lines && vode_lines, "each enabled category should spawn a debugger child");
        zox_tst_check(!zox_has(chunk, CubeLines) && !zox_has(character, CubeLines) && !zox_has(vode, CubeLines),
            "bounds gizmos should leave the parent render components alone");
        if (!chunk_lines || !character_lines || !vode_lines) {
            return 1;
        }
        zox_tst_check(zox_has(chunk_lines, DebugCubeCorner) && !zox_has(character_lines, DebugCubeCorner),
            "terrain boxes should be corner anchored and character boxes centered");
        zox_setv(chunk, Bounds3D, ((float3) { 3, 3, 3 }));
        late_chunk = zox_new();
        zox_setv(late_chunk, Position3D, float3_zero);
        zox_setv(late_chunk, Bounds3D, float3_one);
        zox_add(late_chunk, TerrainChunk);
        step++;
        return 0;
    }
    if (step == 2) {
        zox_tst_check(zox_get_child_by_id(world, chunk, zox_id(BoundsDebugger)) == chunk_lines &&
            zox_getv(chunk_lines, Bounds3D).x == 3, "resizing a target should update the same child");
        zox_tst_check(zox_get_child_by_id(world, late_chunk, zox_id(BoundsDebugger)),
            "targets spawned while a mode is active should get a debugger");
        zox_delete(character);
        zox_tst_check(!zox_valid(character_lines), "deleting a target should delete its debugger");
        set_app_setting_byte(world, main_app, "Terrain Gizmos", 0);
        set_app_setting_byte(world, main_app, "Character Gizmos", 0);
        set_app_setting_byte(world, main_app, "Vode Gizmos", 0);
        step++;
        return 0;
    }
    if (step == 3) {
        zox_tst_check(!zox_valid(chunk_lines) && !zox_valid(vode_lines) &&
            !zox_get_child_by_id(world, late_chunk, zox_id(BoundsDebugger)),
            "turning the modes off should remove their debugger children");
        return 1;
    }

    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    const entity gravity = zox_get_child_by_id(world, main_app, zox_id(SettingGravityGizmos));
    const entity lights = zox_get_child_by_id(world, main_app, zox_id(SettingLightGizmos));
    const entity bones = zox_get_child_by_id(world, main_app, zox_id(SettingBoneGizmos));
    zox_tst_check(gravity && lights && bones, "app should register gizmo settings including Bone Gizmos");
    if (!gravity || !lights || !bones) {
        return 1;
    }

    const entity window = spawn_gizmos_window(world, dbg_player);
    const entity gravity_row = zox_get_link(world, gravity, GizmoSettingRow);
    zox_tst_check(window && gravity_row && zox_get_link(world, gravity_row, SettingLink) == gravity,
        "the Gizmos toggle should link to the app setting");
    const byte enable = !zox_getv(gravity, SettingByte);
    on_new_settings_toggle_toggled(world, &(ToggleEventData) { .e = gravity_row, .value = enable });
    zox_tst_check(zox_debug_gravity == enable && zox_is_enabled(zox_id(gravity_debug_system)) == enable,
        "the gravity setting should enable or disable the visualization system");

    const entity panel = spawn_menu_terminal(world, canvas);
    const entity field = zox_get_child_by_id(world, panel, zox_id(TextInput));
    input_field_set_focus(world, field);
    input_field_set_value(world, field, "/set lights-gizmos 2");
    zox_add(field, TextInputSubmitted);
    zox_tst_check(zox_getv(lights, SettingByte) == 2 && zox_debug_lights == 2,
        "the terminal should apply the selected lighting depth");

    const byte preset = !render_bones;
    toggle_bones_gizmo_preset(world, (ClickEventData) { .clicker = dbg_player });
    const entity bone_row = zox_get_link(world, bones, GizmoSettingRow);
    zox_tst_check(render_bones == preset && transparent_meshes == preset && paint_weights == preset,
        "the Bones preset should still apply all three settings");
    zox_tst_check(bone_row && zox_getv(bone_row, ActiveState) == preset,
        "the Bones preset should update the linked toggle");
    chunk = zox_new();
    zox_setv(chunk, Position3D, float3_zero);
    zox_setv(chunk, Bounds3D, float3_one);
    zox_add(chunk, TerrainChunk);
    character = zox_new();
    zox_setv(character, Position3D, float3_zero);
    zox_setv(character, Bounds3D, float3_one);
    zox_add(character, Character3);
    vode = zox_new();
    zox_setv(vode, Position3D, float3_zero);
    zox_setv(vode, Bounds3D, float3_one);
    zox_setv(vode, VoxelLocalPosition, byte3_zero);
    zox_setv(vode, Brightness, 1);
    set_app_setting_byte(world, main_app, "Terrain Gizmos", 1);
    set_app_setting_byte(world, main_app, "Character Gizmos", 1);
    set_app_setting_byte(world, main_app, "Vode Gizmos", 1);
    step++;
    return 0;
}
