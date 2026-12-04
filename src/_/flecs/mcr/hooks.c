// component lifecycle hooks, for components that own memory (octrees, arrays)
//  - zox_ctor / zox_dtor / zox_copy / zox_move write the hook functions, zox_define_hooks registers all four
//  - flecs copies and moves into a destination that's already constructed: free what it holds first

#define zox_ctor(T, var, ...) ECS_CTOR(T, var, __VA_ARGS__)

#define zox_dtor(T, var, ...) ECS_DTOR(T, var, __VA_ARGS__)

#define zox_copy(T, dst, src, ...) ECS_COPY(T, dst, src, __VA_ARGS__)

#define zox_move(T, dst, src, ...) ECS_MOVE(T, dst, src, __VA_ARGS__)

#define zox_define_hooks(T) \
    ecs_set_hooks_id(world, ecs_id(T), &(ecs_type_hooks_t) { \
        .ctor = ecs_ctor(T), \
        .dtor = ecs_dtor(T), \
        .copy = ecs_copy(T), \
        .move = ecs_move(T), \
    })
