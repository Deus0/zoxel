#include "entity_access.c"
#include "component_registration.c"

typedef struct {
    float value;
} zox_float;

typedef struct {
    int value;
} zox_int;

typedef struct {
    byte value;
} zox_byte;

#define zox_get_idv(e, id, T) \
    (((zox_##T*) ecs_get_id(world, e, id))->value)

#define zox_set_tag(e, T, is_tag) \
    if (is_tag) { zox_add(e, T); } \
    else { zox_remove(e, T); }
