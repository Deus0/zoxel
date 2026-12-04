#define zox_component_string_float3(component) \
    " f3 [%.2fx%.2fx%.2f]", \
    component->value.x, \
    component->value.y, \
    component->value.z

zox_base_type(float3)
