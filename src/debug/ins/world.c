static void test_spawn_realm2(ecs* world, ClickEventData data) {
    (void) data;
    test_spawn_realm(world);
}

static void test_spawn_terrain2(ecs* world, ClickEventData data) {
    (void) data;
    zox_dbg_spawn_terrain(world);
}

static void zox_dbg_spawn_cube_ui(ecs* world, ClickEventData data) {
    zox_dbg_spawn_cube(world, data.clicker);
}

static void zox_dbg_spawn_cube_textured_ui(ecs* world, ClickEventData data) {
    zox_dbg_spawn_cube_textured(world, data.clicker);
}

static void zox_tst_spawn_tilemap_ui(ecs* world, ClickEventData data) {
    zox_tst_spawn_tilemap(world, data.clicker);
}
