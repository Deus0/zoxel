#if defined(zox_tests) && defined(zox_opengl) && defined(zox_windows)
static void (*test_camera_depth)(entity, const char*, float4x4, float3, float2, float2);
#endif
#ifdef zox_tests
uint zox_tst_camera_render_passes = 0;
#endif

// NOTE: NO need to time as it runs systems inside it
void camera_render3_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    if (!rendering) {
        return;
    }
    zox_gpu_enable_depth_test();        // cull for 3D things
    zox_gpu_enable_culling();
    zox_gpu_disable_blend();
    zox_sys_world();
    if (zox_hdr_output_begin) {
        zox_hdr_output_begin(world);    // hdr output: the frame into its canvas (graphics/dat/hdr_output.c)
    }
    zox_sys_begin();
    zox_sys_in(ViewProjectionMatrix);
    zox_sys_in(Position3D);
    zox_sys_in(FieldOfView);
    zox_sys_in(ScreenPosition);
    zox_sys_in(PixelSize);
    zox_sys_in(FogColor);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ViewProjectionMatrix, matrix);
        zox_sys_i(Position3D, position);
        zox_sys_i(FieldOfView, fov);
        zox_sys_i(ScreenPosition, screen_position);
        zox_sys_i(PixelSize, screen_size);
        zox_sys_i(FogColor, fog);
        // pass these data to systems
        renderer_camera = e;
        render_camera_fov = fov->value;
        render_camera_matrix = matrix->value;
        render_camera_position = position->value;
        renderer_fog_color = fog->value;
        render_underwater = zox_has(e, Underwater);
        // set render objects
        uint fbo = zox_has(e, RenderCamera) && zox_has(e, FrameBufferLink) ?
            zox_getv(e, FrameBufferLink) :
            0;
        // rendering to texture: the whole texture, else its part of the screen
        const float2 viewport_position = fbo ?
            float2_zero :
            int2_to_float2(screen_position->value);
        const float2 viewport_size = int2_to_float2(screen_size->value);
        render_viewport_height = viewport_size.y;
        if (fbo) {
            zox_gpu_bind_fbo(fbo);
        }
        zox_gpu_set_viewport(viewport_position, viewport_size);
        render_view_upload(world, e, viewport_position, viewport_size);
        color clear_color = zox_has(e, Color) ?
            zox_getv(e, Color) :
            color_black;
        zox_gpu_set_clear_color(color_to_float4(clear_color));
        // only its viewport, cameras sharing the screen keep what the others drew
        zox_gpu_clear_rect(viewport_position, viewport_size);
        // outlines: a render camera's mask, cleared, drawn to by outlined models (doc/plans/outlines.md)
        render_outlines = fbo && zox_camera_outlines && zox_gpu_outlines_supported() && !zox_xr_active;
        if (render_outlines) {
            zox_gpu_clear_outline_mask();
        }
#if defined(zox_tests) && defined(zox_opengl) && defined(zox_windows)
        if (test_camera_depth) {
            test_camera_depth(e, NULL, matrix->value, position->value, viewport_position, viewport_size);
        }
#endif
        if (dbg_log) {
            // zox_log("Camera [%s] Viewport Color is [%ix%ix%ix%i]", zox_getn(e), clear_color.r, clear_color.g, clear_color.b, clear_color.a);
            zox_log("Rendering 3D [%s]: [%ix%i] Buffer? [%i]",
                zox_getn(e),
                screen_size->value.x,
                screen_size->value.y,
                fbo);
        }
        // TODO: Tag systems as Render2D systems and use tag here
        for (byte j = 0; j < max_render_loop_orders; j++) {
            for (size_t k = 0; k < render3D_systems->size; k++) {
                entity system = render3D_systems->data[k];
                if (!zox_valid(system)) {
                    zox_loge("Render3D System Invalid [%i]", k);
                    continue;
                }
                byte order =
                    zox_has(system, RenderOrder) ?
                        zox_getv(system, RenderOrder) :
                        0;
                if (order == j) {
                    if (dbg_log >= 2) {
                        zox_log(" - %i [%s] (%i)",
                            k,
                            zox_getn(system),
                            j);
                    }
                    zox_gpu_run_system(world, system, zox_has(system, RenderParallel));
#if defined(zox_tests) && defined(zox_opengl) && defined(zox_windows)
                    if (test_camera_depth) {
                        test_camera_depth(e, zox_getn(system), matrix->value, position->value, viewport_position, viewport_size);
                    }
#endif
                }
            }
        }
        if (fbo) {
            zox_gpu_reset_fbo();
            if (zox_camera_bloom()) {
                zox_gpu_fbo_mips(fbo);  // its view's mips for bloom (vulkan made them as its pass ended)
            }
        }
#ifdef zox_tests
        zox_tst_camera_render_passes++;
#endif
    }
    render_underwater = 0;
    render_outlines = 0;
    zox_sys_on_end();
} zoxd_system(camera_render3_system);
