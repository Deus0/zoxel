#pragma once

#define zox_children(world, e) \
    ecs_children(world, e)

#define zox_children_next(it) \
    ecs_children_next(&it)

#define zox_children_end(it) \
    ecs_iter_fini(&it)

#define zox_make_prefab(e)\
    ecs_add_id(world, e, EcsPrefab);

#define zox_prefab()\
    entity e = zox_new();\
    zox_make_prefab(e)

#define zox_instance(prefab) entity e = ecs_new_w_pair(world, EcsIsA, prefab);

#define zox_name(label)\
    zox_set_name_spawned(world, e, label);

#define zox_prefab_name(label)\
    zox_prefab_name2(label, "prefab_")

#define zox_prefab_name2(label, label2)\
    zox_set_name_spawned(world, e, label2 label);

#define zox_sys_e_name zox_sys_get_name(it->entities[i])

#ifdef zox_debug
    #define zox_get_name(e)\
        (zox_valid(e) && zox_alive(e)) ? ecs_get_name(world, e) : (zox_valid(e) ? "Dead" : "Invalid")
    #define zox_sys_get_name(e) \
        (ecs_is_valid(it->world, e) && ecs_is_alive(it->world, e)) ?\
            ecs_get_name(it->world, e) : "Invalid"

#else
    #define zox_get_name(e) \
        ecs_get_name(world, e)
    #define zox_sys_get_name(e) \
        ecs_get_name(it->world, e)
#endif
