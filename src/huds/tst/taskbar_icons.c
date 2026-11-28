// tst: taskbar_icons, every taskbar button's icon is a loaded texture
//  - a png only icon loads nothing without SDL_image (zox_sdl_images, textures/io/fun/png.c): the Identity window's
//    taskbar_status was png only and drew no icon (now taskbar_id.bmp); icons are 32x32 24 bit bmps, black where see through
//  - run: bash bsh/tst.sh taskbar_icons
byte zox_tst_taskbar_icons_ready(ecs* world) {
    zox_tst_waiting = "the taskbar's buttons and the loaded textures";
    if (!zox_valid(taskbar_manager) || !files_hashmap_textures || !zox_get_children_count(world, taskbar_manager)) {
        return 0;
    }
    int missing = 0, count = 0;
    iter it = zox_children(world, taskbar_manager);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const TaskbarData* data = zox_get(it.entities[i], TaskbarData);
            count++;
            if (!zox_valid(string_hashmap_get(files_hashmap_textures, new_string_data(data->texture_name)))) {
                zox_log("[tst] taskbar [%s]: no texture [%s]", data->tooltip_text, data->texture_name);
                missing++;
            }
        }
    }
    zox_tst_check(count && !missing, "[%i] of [%i] taskbar icons aren't loaded textures", missing, count);
    return 1;
}

void zox_tst_taskbar_icons_check(ecs* world) {
    (void) world;
}
