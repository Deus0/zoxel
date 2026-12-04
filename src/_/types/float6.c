#define zox_component_string_float6(component) \
    " f6 [%.2fx%.2fx%.2fx%.2fx%.2fx%.2f]", \
    component->value.x, \
    component->value.y, \
    component->value.z, \
    component->value.w, \
    component->value.u, \
    component->value.v

zox_base_type(float6)
