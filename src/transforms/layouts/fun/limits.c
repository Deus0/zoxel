/*void set_window_bounds_to_canvas(ecs *world, entity e, int2 canvas_size, int2 window_size, float2 anchor) {
    // note: can't actually use components in frame we spawn them
    float2 anchor_reverse = (float2) { 1 - anchor.x, 1 - anchor.y };
    int4 drag_limits = (int4) {
        - canvas_size.x * anchor.x + window_size.x / 2,
        canvas_size.x * anchor_reverse.x - window_size.x / 2,
        - canvas_size.y * anchor.y + window_size.y / 2,
        canvas_size.y * anchor_reverse.y - window_size.y / 2
    };
    zox_set(e, LayoutConstraints, { drag_limits });
}*/
    /*zox_log("Limiting Window [%s] [%ix%ix%ix%i]",
        zox_get_name(e),
        drag_limits.x, drag_limits.y, drag_limits.z, drag_limits.w);*/

static inline void bound_position2(int2* position, int4 b) {
    if (position->x < b.x) {
        position->x = b.x;
    }
    if (position->x > b.y) {
        position->x = b.y;
    }
    if (position->y < b.z) {
        position->y = b.z;
    }
    if (position->y > b.w) {
        position->y = b.w;
    }
}

// pixels of a window kept on its parent (its canvas) at the sides and bottom
#define bound_parent_keep 48

// a window's centre range on its parent, as a desktop's windows: it can go past the edges, but its top edge stays on
//  (its header can be grabbed) and bound_parent_keep of it at the sides and bottom
static inline int4 bound_to_parent(int2 parent, int2 size, float2 anchor) {
    const int2 keep = { int_min(bound_parent_keep, size.x), int_min(bound_parent_keep, size.y) };
    return (int4) {
        -parent.x * anchor.x - size.x / 2 + keep.x,
        parent.x * (1 - anchor.x) + size.x / 2 - keep.x,
        -parent.y * anchor.y - size.y / 2 + keep.y,
        parent.y * (1 - anchor.y) - size.y / 2 };
}

void limit_element(ecs *world, entity e) {
    if (!zox_valid(e) || !zox_has(e, LayoutPosition) || !zox_has(e, LayoutConstraints)) {
        return;
    }
    zox_muter(e, LayoutPosition, pixel_position);
    int4 drag_bounds = zox_getv(e, LayoutConstraints);
    bound_position2(&pixel_position->value, drag_bounds);
}
