// Exercise the same parser and settings override registry used during launch.
static void zox_tst_terrain_arguments_parse(ecs* world) {
    zox_settings_from_args_count = 0;
    terrain_lod_near = 3;
    terrain_lod_far = 16;
    char* invalid[] = { "zoxel", "--near", "-1", "--near", "0", "--near", "9", "--near", "2x", "--near" };
    process_arguments_terrain(world, invalid, sizeof(invalid) / sizeof(*invalid));
    zox_tst_check(terrain_lod_near == 3 && !zox_settings_from_args_count, "invalid near changed launch settings");

    char* missing[] = { "zoxel", "--near", "--far", "24" };
    process_arguments_terrain(world, missing, 4);
    zox_tst_check(terrain_lod_far == 24 && terrain_lod_near == 3, "missing near consumed the far option");

    char* first[] = { "zoxel", "--near", "8", "--far", "6" };
    char* last[] = { "zoxel", "--far", "6", "--near", "8" };
    process_arguments_terrain(world, first, 5);
    zox_tst_check(terrain_lod_near == 6, "near before far exceeded final far");
    process_arguments_terrain(world, last, 5);
    zox_tst_check(terrain_lod_near == 6, "near after far exceeded final far");

    zox_settings_from_args_count = 0;
    char* independent[] = { "zoxel", "--near", "1" };
    process_arguments_terrain(world, independent, 3);
    zox_tst_check(terrain_lod_near == 1 && zox_settings_is_from_args("Near RD") &&
        !zox_settings_is_from_args("Far RD") && !zox_settings_is_from_args("Vertical RD"),
        "near must override only the saved near distance");
}

static byte zox_tst_terrain_arguments_ready(ecs* world) {
    static byte started;
    if (!zox_valid(main_app) || zox_getv(main_app, LoadSettings) != zox_load_settings_end) {
        return 0;
    }
    if (!started) {
        zox_tst_terrain_arguments_parse(world);
        FILE* file = zox_saves_root[0] ? fopen(get_settings_file(settings_game_name), "w") : NULL;
        if (!file) {
            zox_tst_check(0, "could not create temporary terrain settings");
            return 1;
        }
        fputs("Near RD:byte:4\nFar RD:byte:24\nVertical RD:byte:6\n", file);
        fclose(file);
        zox_setv(main_app, LoadSettings, zox_load_settings_run);
        started = 1;
        return 0;
    }
    return 1;
}

static void zox_tst_terrain_arguments_check(ecs* world) {
    (void) world;
    zox_tst_check(terrain_lod_near == 1 && terrain_lod_far == 24 && render_distance_y == 6,
        "after loading settings, near [%i] far [%i] vertical [%i]", terrain_lod_near, terrain_lod_far, render_distance_y);
}
