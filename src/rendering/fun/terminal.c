void process_arguments_rendering(ecs *world, char* args[], int count) {
    (void) world;
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "-e") == 0 || strcmp(args[i], "--opengles") == 0) {
            override_opengl_es = 1;
        } else if (strcmp(args[i], "--nopost") == 0) {
            // cameras draw straight to the screen, no render texture (i.e. comparing gl and vulkan)
            zox_disable_post_processing = 1;
            zox_settings_set_by_args("PostProcessing");
        } else if (!strncmp(args[i], "--", 2) && !strcmp(args[i] + 2, fog_arg_name)) {
            double value;
            if (i + 1 < count && parse_arg_number(args[i + 1], &value)
                && value >= fog_setting_bounds.x && value <= fog_setting_bounds.y) {
                fog_density = (float) value * fog_settings_mul;
                zox_settings_set_by_args("Fog");
                i++;
            } else {
                zox_logw("--fog expects one finite number between 0 and 1");
            }
        }
    }
}
