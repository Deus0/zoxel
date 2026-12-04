static const color_rgb color_render_depths_invisible = { 255, 0, 0 };

static const color_rgb color_render_depths[] = {
    { 255, 0, 0 },     // 0 - vivid red
    { 0, 255, 0 },     // 1 - bright green
    { 0, 0, 255 },     // 2 - electric blue
    { 255, 255, 0 },   // 3 - blazing yellow
    { 255, 0, 255 },   // 4 - magenta shock
    { 0, 255, 255 },   // 5 - cyan glare
    { 255, 165, 0 },   // 6 - orange fire
    { 128, 0, 128 },   // 7 - deep purple
};

static color bounds_debug_color(ecs* world, entity target, byte mode, color fallback) {
    if (mode == zox_cubeline_debug_render_disabled && zox_has(target, RenderDisabled)) {
        return zox_getv(target, RenderDisabled) ? color_red : color_green;
    }
    if (mode == zox_cubeline_debug_verts) {
        const MeshIndicies* indices = zox_get(target, MeshIndicies);
        return indices ? (indices->length ? color_green : color_red) : color_yellow;
    }
    if (mode == zox_cubeline_debug_render_depths && zox_has(target, RenderDepth)) {
        const byte depth = zox_getv(target, RenderDepth);
        if (depth == render_depth_uninitialized) {
            return color_rgb_to_color(color_render_depths_invisible);
        }
        if (depth < sizeof(color_render_depths) / sizeof(*color_render_depths)) {
            return color_rgb_to_color(color_render_depths[depth]);
        }
    }
    return fallback;
}

// TODO: Split up into different systems per mode
void render_depth_color_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(DebugCubeLines);
    zox_sys_in(RenderDepth);
    zox_sys_in(RenderDisabled);
    zox_sys_out(Color);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(DebugCubeLines, mode);
        zox_sys_i(RenderDepth, rdepth);
        zox_sys_i(RenderDisabled, renderDisabled);
        zox_sys_o(Color, colorr);
        if (!mode->value) {
            continue;
        }
        color_rgb output = color_rgb_black;
        if (mode->value == zox_cubeline_debug_render_disabled) {
            if (renderDisabled->value) {
                output = (color_rgb) { 255, 0, 0 };
            } else {
                output = (color_rgb) { 0, 155, 0 };
            }
        } else if (mode->value == zox_cubeline_debug_verts) {
            if (zox_has(e, MeshIndicies)) {
                const MeshIndicies* meshIndicies = zox_get(e, MeshIndicies);
                if (meshIndicies->length == 0) {
                    output = (color_rgb) { 255, 0, 0 };
                } else {
                    output = (color_rgb) { 0, 255, 0 };
                }
            } else {
                output = (color_rgb) { 155, 155, 0 };
            }
        } else if (mode->value == zox_cubeline_debug_render_depths) {
            if (rdepth->value == render_depth_uninitialized) {
                // || rdepth->value == render_depth_invisible) {
                output = color_render_depths_invisible;
            } else if (rdepth->value < 6) {
                output = color_render_depths[rdepth->value];
            }
        } else {
            continue;
        }
        colorr->value = color_rgb_to_color(output);
    }
    zox_sys_on_end();
} zoxd_system(render_depth_color_system);
