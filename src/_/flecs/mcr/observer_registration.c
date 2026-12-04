#pragma once

void zox_observer_internal(
    ecs* world,
    const char* name,
    ecs_iter_action_t callback,
    ecs_entity_t event,
    const char* expr,
    ecs_flags32_t query_flags,
    const char* file,
    int line);

#define zox_observe_expr(function, tag, _expr) {\
    zox_observer_internal(world, #function, function, tag, _expr, 0, __FILE__, __LINE__);\
}

// one that sees disabled entities too (a system and a plain observer skip them), i.e. freeing a hidden mesh's gpu buffers
#define zox_observe_disabled(function, tag, ...) {\
    zox_observer_internal(world, #function, function, tag, #__VA_ARGS__, EcsQueryMatchDisabled, __FILE__, __LINE__);\
}

#define zox_observe(function, tag, ...)\
    zox_observe_expr(function, tag, #__VA_ARGS__)
