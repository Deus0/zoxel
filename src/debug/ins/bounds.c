#ifdef zox_debug
static byte terrain_gizmo_mode;
static byte character_gizmo_mode;
static byte vode_gizmo_mode;

static void sync_bounds_debugger(ecs* world, entity parent, byte mode, byte corner, color tint) {
    if (!zox_has(parent, Position3D) || !zox_has(parent, Bounds3D)) {
        return;
    }
    const float3 bounds = zox_getv(parent, Bounds3D);
    const entity debugger = zox_get_child_by_id(world, parent, zox_id(BoundsDebugger));
    if (bounds.x <= 0 || bounds.y <= 0 || bounds.z <= 0) {
        if (debugger) {
            zox_delete(debugger);
        }
        return;
    }
    if (!debugger) {
        const entity created = spawn_bounds_debugger(world, parent, bounds, mode, corner);
        zox_setv(created, Color, tint);
        return;
    }
    zox_setm(debugger, DebugCubeLines, mode);
    zox_setm(debugger, Bounds3D, bounds);
    zox_setm(debugger, Color, tint);
}

static inline byte is_vode_bounds_target(ecs* world, entity e) {
    return zox_has(e, VoxelLocalPosition) && (zox_has(e, Brightness) || zox_has(e, VoxCracks));
}

static void bounds_debugger_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (terrain_gizmo_mode) {
        zox_each_begin(TerrainChunk);
            sync_bounds_debugger(world, e, terrain_gizmo_mode, 1, color_white);
        zox_each_end();
    }
    if (character_gizmo_mode) {
        zox_each_begin(Character3);
            const color tint = character_gizmo_mode == zox_cubeline_debug_character_types
                ? (zox_has(e, PlayerCharacter) ? color_green : color_cyan) : color_white;
            sync_bounds_debugger(world, e, character_gizmo_mode, 0, tint);
        zox_each_end();
    }
    if (vode_gizmo_mode) {
        zox_each_begin(VoxelLocalPosition);
            if (is_vode_bounds_target(world, e)) {
                sync_bounds_debugger(world, e, vode_gizmo_mode, 0, color_white);
            }
        zox_each_end();
    }
    // Deleting through the system stage keeps the live child iterator stable.
    zox_each_begin(BoundsDebugger);
        const entity parent = zox_get_parent(world, e);
        const byte active = parent && zox_has(parent, Position3D) && zox_has(parent, Bounds3D) &&
            ((terrain_gizmo_mode && zox_has(parent, TerrainChunk)) ||
             (character_gizmo_mode && zox_has(parent, Character3)) ||
             (vode_gizmo_mode && is_vode_bounds_target(world, parent)));
        if (!active) {
            zox_delete(e);
        }
    zox_each_end();
    if (!terrain_gizmo_mode && !character_gizmo_mode && !vode_gizmo_mode) {
        zox_set_enabled_id(it->system, 0);
    }
    zox_sys_on_end();
} zoxd_system(bounds_debugger_system);

static void set_bounds_gizmo_mode(ecs* world, byte* current, byte mode) {
    if (*current != mode) {
        *current = mode;
        zox_set_enabled(bounds_debugger_system, 1);
    }
}
#endif
