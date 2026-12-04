#define zox_component_string_int4(component) \
    " i4 [%ix%ix%ix%i]", \
    component->value.x, \
    component->value.y, \
    component->value.z, \
    component->value.w

zox_base_type(int4)
