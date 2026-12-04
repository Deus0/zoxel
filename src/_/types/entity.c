#define zox_component_string_entity(c) \
    " e [%s]", zox_valid(c->value) ? zox_get_name(c->value) : "0"

zox_base_type(entity)

// add to tilemap link
#define zox_component_parented(T) zoxc_entity(T)\
    void on_destroyed_##T(iter *it) {\
        zox_sys_world()\
        zox_sys_begin()\
        zox_sys_out(T)\
        for (int i = 0; i < it->count; i++) {\
            zox_sys_o(T, component)\
            zox_delete(component->value);\
            component->value = 0;\
        }\
    }
