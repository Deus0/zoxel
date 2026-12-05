// gpu dispose and restore: an app minimized, android's lost context, a fullscreen alt tab
//  - one-off walks, not systems: each module adds a function that walks its gpu links (zox_each_begin)
//  - disabled entities too (a system skips them: a hidden lod mesh kept a dead buffer), prefabs hold nothing
zox_hook(gpu_dispose, (ecs* world), (world))
zox_hook(gpu_restore, (ecs* world), (world))

byte did_dispose_resources = 0;
#ifdef zox_tests
uint zox_gpu_disposals = 0;
uint zox_gpu_restores = 0;
#endif

// entities whose gpu resources must be restored: a dispose released their links, or their initialization was skipped
// while disposed. Other zero links stay zero; a dirty mesh does not imply that its initialization was interrupted.
static inline void zox_disposed_add(entity_array_d** list, entity e) {
    if (!*list) {
        *list = create_entity_array_d(initial_dynamic_array_size);
    }
    entity_array_d_add(*list, e);
}

// each entity of a disposed list still alive with T: e and its T, the list is let go of after
//  - zox_disposed_begin(list, T, name); ... zox_disposed_end(list);
#define zox_disposed_begin(list, T, name)\
    if (list) {\
        for (size_t list_i = 0; list_i < list->size; list_i++) {\
            const entity e = list->data[list_i];\
            T* name = zox_valid(e) ? zox_get_mut(e, T) : NULL;\
            if (!name) continue

#define zox_disposed_end(list)\
        }\
        dispose_entity_array_d(list);\
        list = NULL;\
    }

void opengl_dispose_resources(ecs *world) {
    if (!did_dispose_resources) {
        did_dispose_resources = 1;
        rendering = 0;
        minimized = 1; // move this to a system and function for app! when implement multi apps
        updating_time = 0; // timesteps a bit low atm so pause while minimizing
        run_hook_gpu_dispose(world);
#ifdef zox_tests
        zox_gpu_disposals++;
#endif
#if defined(zox_vulkan) && defined(zox_android)
        zox_sdl_vulkan_lost();  // android destroys the window's surface in the background
#endif
    }
}

void opengl_restore_resources(ecs *world) {
    if (did_dispose_resources) {
        did_dispose_resources = 0;
#if defined(zox_vulkan) && defined(zox_android)
        zox_sdl_vulkan_found(zox_valid(main_app) && zox_has(main_app, SDLWindow) ? zox_getv(main_app, SDLWindow) : NULL);
#endif
        run_hook_gpu_restore(world);
#ifdef zox_tests
        zox_gpu_restores++;
#endif
        rendering = 1;
        minimized = 0;
        updating_time = 1;
        skip_time_to_current();
    }
}

// a material's cached uniform locations (T, made by create_T) looked up again: a restore relinked its program
#define zox_gpu_relocate(T)\
    zox_each_begin(T);\
        const MaterialGPULink* material = zox_get(e, MaterialGPULink);\
        if (!material || !material->value) continue;\
        zox_each_o(T, data);\
        *data = create_##T(material->value);\
    zox_each_end()
