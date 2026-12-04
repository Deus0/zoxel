#include <ctype.h>

entity spawn_setting(ecs *world, entity prefab, entity parent, const char* name) {
    zox_instance(prefab);
    zox_name("setting");
    zox_set_parent(world, e, parent);
    set_ZoxName(world, e, name);
    char arg_name[64];
    size_t i = 0;
    while (name[i] && i + 1 < sizeof(arg_name)) {
        arg_name[i] = name[i] == ' ' ? '-' : tolower((unsigned char) name[i]);
        i++;
    }
    arg_name[i] = 0;
    const entity arg = spawn_arg(world, parent, arg_name);
    zox_link(world, arg, SettingLink, e);
    zox_add(arg, SetSetting);
    char usage[96];
    snprintf(usage, sizeof(usage), "/set %s <value>", arg_name);
    set_ArgUsage(world, arg, usage);
    return e;
}

entity spawn_setting_byte(ecs* world, entity parent, const char* name, byte value) {
    entity e = spawn_setting(world, prefab_setting, parent, name);
    zox_set(e, SettingByte, { value });
    zox_add(e, SettingToggle);
    return e;
}

entity spawn_setting_byte_slider(ecs* world, entity parent, const char* name, byte value, byte2 bounds) {
    entity e = spawn_setting(world, prefab_setting, parent, name);
    zox_set(e, SettingByte, { value });
    zox_add(e, SettingByteSlider);
    zox_set(e, SettingByteBounds, { bounds });
    return e;
}

entity spawn_setting_float(ecs* world, entity parent, const char* name, float value, float2 bounds) {
    entity e = spawn_setting(world, prefab_setting, parent, name);
    zox_set(e, SettingFloat, { value });
    zox_set(e, SettingFloatBounds, { bounds });
    zox_add(e, SettingFloatSlider);
    return e;
}

// a setting's tags: its tab on the options menu (SettingTabVideo...) and its own (SettingFog...), its module's
//  observer finds it by, not its name (its name is its label and its key in the settings file)
entity setting_tags(ecs* world, entity e, entity tab, entity id) {
    zox_add_id(e, tab);
    zox_add_id(e, id);
    return e;
}
