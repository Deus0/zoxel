#pragma once

#define zox_add_module(T) \
    ecs_import_c(world, import_##T, #T)

#define zox_module_dispose(function) \
    ecs_atfini(world, function, NULL);

extern int zox_statistics_modules;
void zox_debug_module(ecs *world, const char *name, ecs_entity_t module_type);

#define zox_module(T) \
    ECS_MODULE(world, T); \
    zox_statistics_modules++; \
    zox_debug_module(world, #T, ecs_id(T))
