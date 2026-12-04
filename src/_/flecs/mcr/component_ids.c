#pragma once
#include <flecs.h>
#include "component_registration.c"
#include "../../collections/data/component_types.c"

typedef ecs_world_t ecs;

#define zox_id_linkage
#define zox_tag_extern(T) extern ECS_DECLARE(T)
#define zoxc_id_extern(T) extern ECS_COMPONENT_DECLARE(T)
#ifdef zox_scan_components
    #define zox_tag(T) zox_header_tag(T)
    #define zoxc_custom(T) zox_header_component(T)
    #define zoxc(T, type) zox_header_value(T, type)
#else
    #define zox_tag(T) zox_id_linkage ECS_DECLARE(T)
    #define zoxc_custom(T) zox_id_linkage ECS_COMPONENT_DECLARE(T)
    #define zoxc(T, type) zox_component_type(T, type); zoxc_custom(T)
#endif

#define zox_component_type(T, type) typedef struct { type value; } T
#define zoxc_float(T) zoxc(T, float)
#define zoxc_extern(T, type) zox_component_type(T, type); extern ECS_COMPONENT_DECLARE(T)
#define zoxc_float2(T) zoxc(T, float2)
#define zoxc_float3(T) zoxc(T, float3)
#define zoxc_float4(T) zoxc(T, float4)
#define zoxc_float6(T) zoxc(T, float6)
#define zoxc_byte(T) zoxc(T, byte)

#define zoxc_byte2(T) \
    zoxc(T, byte2)

#define zoxc_int(T) \
    zoxc(T, int)

#define zoxc_int2(T) \
    zoxc(T, int2)

#define zoxc_int4(T) \
     zoxc(T, int4)

#define zoxc_uint(T) \
    zoxc(T, uint)

#define zoxc_entity(T)\
    zoxc(T, entity)
