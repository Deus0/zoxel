#pragma once

#define zox_id(name)\
    ecs_id(name)

#define zox_add_id(e, id) \
    ecs_add_id(world, e, id)

#define zoxd(T) ECS_COMPONENT_DEFINE(world, T)

// === TAGS ===

#define zoxd_tag(T)\
    ECS_TAG_DEFINE(world, T)

// NOTE: Can only be used on TAGS
// NOTE: Can only be used by TAGS that arn't used in system queries
#define zox_dont_fragment(T) \
     zox_add_id(zox_id(T), EcsDontFragment)

//#define zox_dont_fragment(T) { }

// NOTE: Avoid for system queries, use for zox_has checks
#define zoxd_nf_tag(T)\
    zoxd_tag(T); \
    zox_dont_fragment(T)

// A link to one target, linking again replaces the old target (Exclusive)
//  - use zox_link / zox_set_link / zox_get_link, avoid in system queries
#define zoxd_nf_link(T)\
    zoxd_tag(T); \
    zox_add_id(zox_id(T), EcsExclusive); \
    zox_dont_fragment(T)

// An Exclusive link, the linking entity is deleted when its target is (OnDeleteTarget, Delete)
//  - i.e. a 3D UI is deleted with the character it is held by
#define zoxd_nf_link_owned(T)\
    zoxd_tag(T); \
    zox_add_id(zox_id(T), EcsExclusive); \
    ecs_add_pair(world, zox_id(T), EcsOnDeleteTarget, EcsDelete); \
    zox_dont_fragment(T)

// A link to many targets, iterate with zox_each_link, count with zox_get_links_count
//  - targets are not kept in insertion order
#define zoxd_nf_links(T)\
    zoxd_nf_tag(T)

// so we can change fragmentation rules here
#define zoxd_tag_event(T)\
    zoxd_tag(T)

#ifdef flecs_profiler
#define zoxd_reflect_1(T, Type) \
    ecs_struct(world, { \
        .entity = zox_id(T), \
        .members = { \
            { .name = "value", .type = zox_id(Type) } \
        } \
    })

#define zoxd_reflect_2(T, Type) \
    ecs_struct(world, { \
        .entity = zox_id(T), \
        .members = { \
            { .name = "x", .type = zox_id(Type) }, \
            { .name = "y", .type = zox_id(Type) } \
        } \
    })

#define zoxd_reflect_3(T, Type) \
    ecs_struct(world, { \
        .entity = zox_id(T), \
        .members = { \
            { .name = "x", .type = zox_id(Type) }, \
            { .name = "y", .type = zox_id(Type) }, \
            { .name = "z", .type = zox_id(Type) } \
        } \
    })

#define zoxd_reflect_4(T, Type) \
    ecs_struct(world, { \
        .entity = zox_id(T), \
        .members = { \
            { .name = "x", .type = zox_id(Type) }, \
            { .name = "y", .type = zox_id(Type) }, \
            { .name = "z", .type = zox_id(Type) }, \
            { .name = "w", .type = zox_id(Type) } \
        } \
    })
#else
#define zoxd_reflect_1(T, Type)
#define zoxd_reflect_2(T, Type)
#define zoxd_reflect_3(T, Type)
#define zoxd_reflect_4(T, Type)
#endif

#define zoxd_byte(T)\
    extern entity_array_d* component_ids_byte; \
    zoxd(T);\
    entity_array_d_add(component_ids_byte, zox_id(T));\
    zoxd_reflect_1(T, ecs_u8_t)

#define zoxd_byte2(T)\
    extern entity_array_d* component_ids_byte2; \
    zoxd(T);\
    entity_array_d_add(component_ids_byte2, ecs_id(T));\
    zoxd_reflect_2(T, ecs_u8_t)

#define zoxd_int(T)\
    extern entity_array_d* component_ids_int; \
    zoxd(T);\
    entity_array_d_add(component_ids_int, ecs_id(T)); \
    zoxd_reflect_1(T, ecs_i32_t)

#define zoxd_int2(T)\
    extern entity_array_d* component_ids_int2; \
    zoxd(T);\
    entity_array_d_add(component_ids_int2, ecs_id(T)); \
    zoxd_reflect_2(T, ecs_i32_t)

#define zoxd_int4(T)\
    extern entity_array_d* component_ids_int4; \
    zoxd(T);\
    entity_array_d_add(component_ids_int4, ecs_id(T)); \
    zoxd_reflect_4(T, ecs_i32_t)

#define zoxd_uint(T)\
    extern entity_array_d* component_ids_uint; \
    zoxd(T);\
    entity_array_d_add(component_ids_uint, ecs_id(T)); \
    zoxd_reflect_1(T, ecs_u32_t)

#define zoxd_entity(T)\
    extern entity_array_d* component_ids_entity; \
    zoxd(T);\
    entity_array_d_add(component_ids_entity, ecs_id(T)); \
    zoxd_reflect_1(T, ecs_entity_t)

#define zoxd_float(T)\
    extern entity_array_d* component_ids_float; \
    zoxd(T);\
    entity_array_d_add(component_ids_float, ecs_id(T)); \
    zoxd_reflect_1(T, ecs_f32_t)

#define zoxd_float2(T)\
    extern entity_array_d* component_ids_float2; \
    zoxd(T);\
    entity_array_d_add(component_ids_float2, ecs_id(T)); \
    zoxd_reflect_2(T, ecs_f32_t)

#define zoxd_float3(T)\
    extern entity_array_d* component_ids_float3; \
    zoxd(T);\
    entity_array_d_add(component_ids_float3, zox_id(T)); \
    zoxd_reflect_3(T, ecs_f32_t)

#define zoxd_float4(T)\
    extern entity_array_d* component_ids_float4; \
    zoxd(T);\
    entity_array_d_add(component_ids_float4, ecs_id(T)); \
    zoxd_reflect_4(T, ecs_f32_t)

#define zoxd_float6(T)\
    extern entity_array_d* component_ids_float6; \
    zoxd(T);\
    entity_array_d_add(component_ids_float6, ecs_id(T));
