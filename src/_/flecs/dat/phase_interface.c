#pragma once

#define zoxp_update zoxp_pre_physics

extern ecs_entity_t zoxp_pre_physics, zoxp_layouts, zoxp_transform_end, zoxp_transform_hierarchy, zoxp_pre_end;
#define zoxp_reset zoxp_pre_end
#define zoxp_remove zoxp_reset // zoxp_begin
