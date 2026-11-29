#include "block_health.c"

// we should just add dirty hook to the settings entities

void app_initialize_vodes(ecs* world, entity app) {
    setting_tags(world, spawn_setting_byte(world, app, "Vox Cracks", block_vox_cracks), zox_id(SettingTabVideo),
        zox_id(SettingVoxCracks));
#ifdef zox_debug_settings
    setting_tags(world, spawn_setting_byte(world, app, "No Vodes", zox_disable_vodes), zox_id(SettingTabDebug), zox_id(SettingNoVodes));
#endif
}

void zox_events_vodes3(ecs* world) {
    zox_on_add(
        block_health_event,
        [in] stats.StatValue,
        [in] stats.StatValueMax,
        [none] stats.StatState,
        [none] core.Dirty,
    );
    zox_muter(prefab_app, InitializeEvent, event);
    add_to_InitializeEvent(event, app_initialize_vodes);
}
