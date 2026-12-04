/*void print_terrain_settings() {
    zox_logv(" > terrain settings set")
    // zox_log("     + terrain seed is [%i]\n", (int) terrain_seed)
    zox_logv("     + terrain_depth is [%i]", terrain_depth)
    // zox_log("     + render distance is [%i]", terrain_spawn_distance)
    zox_logv("     + terrain vertical is [%i]", terrain_vertical)
    zox_logv("     + height noise frequency is [%f]", terrain_frequency)
    zox_logv("     + lowest low is [%i]", lowest_voxel_height)
}*/

// args win over the settings file (see zox_settings_set_by_args)
static inline void zox_terrain_size_set_by_args() {
    if (terrain_lod_near > terrain_lod_far) {
        terrain_lod_near = terrain_lod_far;
    }
    zox_settings_set_by_args("Far RD");
    zox_settings_set_by_args("Near RD");
    zox_settings_set_by_args("Vertical RD");
}

void process_arguments_terrain(ecs *world, char* args[], int count) {
    (void) world;
    int requested_near = -1;
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--gpu_meshing") == 0) {
            // solid chunk meshes meshed by a compute shader (doc/plans/gpu_meshing.md)
            zox_chunks3_gpu_meshing = 1;
            zox_settings_set_by_args("GPU Meshing");
            zox_logv("+ [gpu meshing] chunks meshed on the gpu")
        } else if (strcmp(args[i], "--greedy_meshing") == 0 || strcmp(args[i], "--no_greedy_meshing") == 0) {
            // vox models' faces merged where they draw the same (chunks3/fun/greedy.c), on by default
            zox_greedy_mesh = args[i][2] == 'g';
            zox_settings_set_by_args("Greedy Meshing");
        } else if (strcmp(args[i], "--vox_gpu_meshing") == 0) {
            zox_vox_gpu_meshing = 1;
        } else if (strcmp(args[i], "--vox_cpu_meshing") == 0) {
            zox_vox_gpu_meshing = 0;
        } else if (strcmp(args[i], "--cpu_meshing") == 0) {
            // chunk meshes built on the cpu (vulkan meshes on the gpu by default)
            zox_chunks3_gpu_meshing = 0;
            zox_settings_set_by_args("GPU Meshing");
            zox_logv("+ [cpu meshing] chunks meshed on the cpu")
        } else if (strcmp(args[i], "--flatlands") == 0) {
            zox_flatlands = 1;
            zox_log("+ [flatlands] flat terrain")
        } else if (strcmp(args[i], "--tiny") == 0) {
            terrain_lod_far = 3;
            render_distance_y = 3;
            zox_logv("+ [tiny terrain] [%ix%i]", terrain_lod_far, render_distance_y)
            zox_terrain_size_set_by_args();
        } else if (strcmp(args[i], "--medium") == 0) {
            terrain_lod_far = 6;
            render_distance_y = 3;
            zox_logv("+ [medium terrain] [%ix%i]", terrain_lod_far, render_distance_y)
            zox_terrain_size_set_by_args();
        } else if (strcmp(args[i], "--near") == 0) {
            const char* value = i + 1 < count ? args[i + 1] : "";
            char* end;
            const long radius = strtol(value, &end, 10);
            if (end == value || *end || radius < terrain_lod_near_min || radius > terrain_lod_near_max) {
                zox_logw("--near expects an integer from %i to %i", terrain_lod_near_min, terrain_lod_near_max);
                continue;
            }
            requested_near = (int) radius;
            i++;
        } else if (strcmp(args[i], "--far") == 0 && i + 1 < count) {
            // a far distance of its own, i.e. tests on the user's (--stress --far 8)
            terrain_lod_far = (byte) atoi(args[++i]);
            zox_logv("+ [far terrain] [%i]", terrain_lod_far)
            zox_terrain_size_set_by_args();
        } else if (strcmp(args[i], "--vertical") == 0 && i + 1 < count) {
            // chunks streamed up and down, the land's highest is this many chunks tall (heights/fun, heights are bytes:
            //  past 255 blocks only more sky)
            render_distance_y = (byte) atoi(args[++i]);
            zox_logv("+ [vertical terrain] [%i]", render_distance_y)
            zox_terrain_size_set_by_args();
        } else if (strcmp(args[i], "--large") == 0) {
            terrain_lod_far = 12;
            render_distance_y = 4;
            zox_logv("+ [large terrain] [%ix%i]", terrain_lod_far, render_distance_y)
            zox_terrain_size_set_by_args();
        }
    }
    if (requested_near >= 0) {
        terrain_lod_near = (byte) int_min(requested_near, terrain_lod_far);
        zox_settings_set_by_args("Near RD");
        zox_logv("+ [near terrain] [%i]", terrain_lod_near)
    }
}
