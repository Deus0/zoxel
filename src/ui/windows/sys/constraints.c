// NOTE: Sets window cconstraints on init
void canvas_bounds_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    // zox_sys_in(Initialize);
    zox_sys_in(LayoutSize);
    zox_sys_in(Anchor);
    zox_sys_out(LayoutConstraints);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        // zox_sys_i(Initialize, initialize);
        zox_sys_i(LayoutSize, size);
        zox_sys_i(Anchor, anchor);
        zox_sys_o(LayoutConstraints, constraints);
        /*if (initialize->value != zox_dirty_active) {
            continue;
        }*/
        entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas));
        if (!zox_valid(canvas)) {
            zox_loge("Invalid Canvas for Window %s", zox_get_name(e));
            continue;
        }
        // set_window_bounds_to_canvas(world, e, zox_getv(canvas, LayoutSize), size, anchor->value);
        constraints->value = bound_to_parent(zox_getv(canvas, LayoutSize), size->value, anchor->value);
    }
    zox_sys_on_end();
} zoxd_system(canvas_bounds_system);
