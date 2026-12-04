const float cube_lines_length = 1.0f;

// TODO: Use Instancing here, lags!
void cube_line_render_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const MaterialLine3D* line3D = line3D_material_begin(world);
    if (!line3D) {
        zox_sys_on_end();
        return;
    }
    zox_gpu_enable_polyoffset_lines();
    zox_sys_begin();
    zox_sys_in(DebugCubeLines);
    zox_sys_in(LineThickness);
    zox_sys_in(Color);
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(Bounds3D);
    camera_filtering_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(DebugCubeLines, dmode);
        zox_sys_i(LineThickness, thickness);
        zox_sys_i(Color, fill);
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(Bounds3D, bounds);
        if (!dmode->value) {
            continue;
        }
        camera_filtering_check();
        float3 b = bounds->value;
        if (zox_has(e, DebugCubeShrink)) {
            float shrink = zox_getv(e, DebugCubeShrink);
            b = float3_scale(b, shrink);
        }
        float3 p = position->value;
        float4 q = rotation->value;
        color tint = fill->value;
        if (zox_has(e, BoundsDebugger)) {
            const entity parent = zox_get_parent(world, e);
            if (!zox_valid(parent) || !zox_has(parent, Position3D)) {
                continue;
            }
            p = zox_getv(parent, Position3D);
            q = zox_has(parent, Rotation3D) ? zox_getv(parent, Rotation3D) : quaternion_identity;
            tint = bounds_debug_color(world, parent, dmode->value, tint);
        }
        if (zox_has(e, DebugCubeCorner)) {
            const float3 offset = zox_has(e, BoundsDebugger)
                ? float4_rotate_float3(q, bounds->value) : bounds->value;
            p = float3_add(p, offset);
        }
        zox_gpu_line_thickness(thickness->value * get_viewport_scale());
        zox_gpu_color(line3D->color, tint);
        byte depth_test_disabled =
            zox_has(e, DisableDepthTest) ?
                1 :
                0;
        if (depth_test_disabled) {
            zox_gpu_disable_depth_test();
        }
        if (tint.a != 255) {
            zox_gpu_enable_blend();
        }
        if (dmode->value == zox_cubeline_debug_transforms) {
            // up axis
            // zox_gpu_line(p, (float3) { p.x, p.y + cube_lines_length, p.z });
            // set_line3D_color(lines_color);
            float3 up_vector = (float3) { 0, cube_lines_length, 0 };
            float4_rotate_float3_p(q, &up_vector);
            float3_add_float3_p(&up_vector, p);
            zox_gpu_line(line3D->position, p, up_vector);
            // forward axis
            // set_line3D_color(lines_color);
            float3 forward_vector = (float3) { 0, 0, cube_lines_length };
            float4_rotate_float3_p(q, &forward_vector);
            float3_add_float3_p(&forward_vector, p);
            zox_gpu_line(line3D->position, p, forward_vector);
            // right axis
            // set_line3D_color(lines_color);
            float3 right_vector = (float3) { cube_lines_length, 0, 0 };
            float4_rotate_float3_p(q, &right_vector);
            float3_add_float3_p(&right_vector, p);
            zox_gpu_line(line3D->position, p, right_vector);
        } else {
            // get corners of cube
            float3 top_right = (float3) { b.x, b.y, b.z };
            float3 top_left = (float3) { - b.x, b.y, b.z };
            float3 top_right2 = (float3) { b.x, b.y, - b.z };
            float3 top_left2 = (float3) { - b.x, b.y, - b.z };
            float3 bottom_right = (float3) { b.x, - b.y, b.z };
            float3 bottom_left = (float3) { - b.x, - b.y, b.z };
            float3 bottom_right2 = (float3) { b.x, - b.y, - b.z };
            float3 bottom_left2 = (float3) { - b.x, - b.y, - b.z };
            float4_rotate_float3_p(q, &top_right);
            float4_rotate_float3_p(q, &top_left);
            float4_rotate_float3_p(q, &top_right2);
            float4_rotate_float3_p(q, &top_left2);
            float4_rotate_float3_p(q, &bottom_right);
            float4_rotate_float3_p(q, &bottom_left);
            float4_rotate_float3_p(q, &bottom_right2);
            float4_rotate_float3_p(q, &bottom_left2);
            /*float depth_bias = zox_has(e, CubeLineExtrude) ?
                zox_getv(e, CubeLineExtrude) :
                0;*/
            float extrude = 0;
            /*if (depth_bias) {
                zox_gpu_polyoffset(
                    -50000 * depth_bias,
                    -50000 * depth_bias);
            }*/
            /*float3_add_float3_p(&top_right, p);
            float3_add_float3_p(&top_left, p);
            float3_add_float3_p(&top_right2, p);
            float3_add_float3_p(&top_left2, p);
            float3_add_float3_p(&bottom_right, p);
            float3_add_float3_p(&bottom_left, p);
            float3_add_float3_p(&bottom_right2, p);
            float3_add_float3_p(&bottom_left2, p);
            // top
            zox_gpu_line(line3D->position, top_left, top_right);
            zox_gpu_line(line3D->position, top_left2, top_right2);
            zox_gpu_line(line3D->position, top_left, top_left2);
            zox_gpu_line(line3D->position, top_right, top_right2);
            // bottom
            zox_gpu_line(line3D->position, bottom_left, bottom_right);
            zox_gpu_line(line3D->position, bottom_left2, bottom_right2);
            zox_gpu_line(line3D->position, bottom_left, bottom_left2);
            zox_gpu_line(line3D->position, bottom_right, bottom_right2);
            // vertical
            zox_gpu_line(line3D->position, bottom_right, top_right);
            zox_gpu_line(line3D->position, bottom_left, top_left);
            zox_gpu_line(line3D->position, bottom_right2, top_right2);
            zox_gpu_line(line3D->position, bottom_left2, top_left2);*/

            float shrink = zox_has(e, CubeLineShrink) ? zox_getv(e, CubeLineShrink) : 1;
            byte sides = zox_has(e, CubeLineSides) ? zox_getv(e, CubeLineSides) : 255;
            // top
            if (sides & (1 << (direction_up + 1))) {
                zox_gpu_quad_lines(line3D->position, p, top_left, top_right, top_left2, top_right2, (float3) { shrink, 1, shrink }, (float3) { 0, extrude, 0 });
            }
            // bottom
            if (sides & (1 << (direction_down + 1))) {
                zox_gpu_quad_lines(line3D->position, p, bottom_left, bottom_right, bottom_left2, bottom_right2, (float3) { shrink, 1, shrink },  (float3) { 0, -extrude, 0 });
            }
            // back
            if (sides & (1 << (direction_back + 1))) {
                zox_gpu_quad_lines(line3D->position, p, top_left2, top_right2, bottom_left2, bottom_right2, (float3) { shrink, shrink, 1 },  (float3) { 0, 0, -extrude });
            }
            // front
            if (sides & (1 << (direction_front + 1))) {
                zox_gpu_quad_lines(line3D->position, p, top_left, top_right, bottom_left, bottom_right, (float3) { shrink, shrink, 1 },  (float3) { 0, 0, extrude });
            }
            // left
            if (sides & (1 << (direction_left + 1))) {
                zox_gpu_quad_lines(line3D->position, p, top_left, bottom_left, top_left2, bottom_left2, (float3) { 1, shrink, shrink }, (float3) { -extrude, 0, 0 });
            }
            // right
            if (sides & (1 << (direction_right + 1))) {
                zox_gpu_quad_lines(line3D->position, p, top_right, bottom_right, top_right2, bottom_right2, (float3) { 1, shrink, shrink }, (float3) { extrude, 0, 0 });
            }
            /*if (depth_bias) {
                zox_gpu_polyoffset(0, 0);
            }*/
        }
        if (tint.a != 255) {
            zox_gpu_disable_blend();
        }
        if (depth_test_disabled) {
            zox_gpu_enable_depth_test();
        }
        zox_sys_increment();
    }
    zox_gpu_disable_polyoffset_lines();
    zox_gpu_disable_attribute(line3D->position);
    zox_disable_material();
    zox_sys_on_end();
} zoxd_system(cube_line_render_system);

