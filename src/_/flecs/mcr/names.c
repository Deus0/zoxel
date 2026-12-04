#include "entity_interface.c"
// #define zox_debug_spawning






// an entity's components as text, for logs saying what an unexpected entity is; the caller frees it
#define zox_type_string(e)\
    ecs_type_str(world, ecs_get_type(world, e))

#define zox_sys_name() \
    ecs_get_name(it->world, it->system)

#define zox_set_name(e, name)\
    ecs_set_name(world, e, name)

#define zox_get_name_type(type)\
    zox_get_name(ecs_id(type))

#define zox_get_namespace(e)\
    ecs_get_fullpath(world, e)



// -- ? --
void zox_set_entity_name(
    ecs *world,
    entity e,
    const char* name)
{
    if (!e || !name) {
        return;
    }
    //char name_buffer[128]; // Adjust size if needed
    //get_entity_string_stack(name_buffer, sizeof(name_buffer), e, name);
    char buffer[128]; // ample stack buffer, tune size
    int nlen = snprintf(buffer, sizeof(buffer), "%s_%lu", name, (unsigned long)e);
    if (nlen < 0 || nlen >= (int)sizeof(buffer)) {
        zox_loge("Entity name too long");
        return;
    }
    ecs_set_name(world, e, buffer);
}

void zox_set_name_spawned(ecs *world, entity e, const char* name) {
#ifdef zox_names
    zox_set_entity_name(world, e, name);
#endif
}

#define zox_set_unique_name(e, name)\
    zox_set_name_spawned(world, e, name)




#define zox_set_name_e(e, name)\
    zox_set_entity_name(world, e, name);
