#define zox_component_string_entities(c) " ee [%i]", c->value.length

zox_base_type(entities)



// Weak is without the Destruction Hooks
#define zoxc_entitiesw(T)\
    /*entity_array_d_add(component_ids_entities, ecs_id(T));*/ \
    zoxc_arrayd(T, entity)

#define zoxd_entitiesw(T) \
    zoxd_arrayd(T) \
    entity_array_d_add(component_ids_entities, ecs_id(T));
