#include "initialize.c"
#include "resize.c"
#include "screen.c"

void zox_systems_render_textures(ecs* world) {
    zox_observer(screen_render_texture_camera_event, EcsOnSet,
        [in] cameras.ScreenToCanvas, [none] cameras.Camera);
    zox_on_add(screen_render_texture_camera_event,
        [in] cameras.ScreenToCanvas, [none] cameras.Camera, [none] core.Dirty);
    zox_on_add(screen_render_texture_canvas_event, [none] layouts.Canvas, [none] core.Dirty);
    zox_system(
        screen_render_texture_system,
        zoxp_update,
        [in] layouts.LayoutSize,
        [out] rendering.TextureSize,
        [none] render_textures.RenderTextureScreen,
        [none] layouts.LayoutSizeUpdate,
    );
    // main thread: it sizes the camera's texture and render buffer on the gpu (gl's context is the main thread's; a
    //  worker's call crashed nvidia's driver, tst camera_downscale). In zoxp_render, main thread already (no merges of
    //  its own, tst pipeline_syncs), after zoxp_update's screen_render_texture_system sets the TextureSize it reads;
    //  LayoutSizeUpdate lasts till zoxp_remove. zoxp_gpu_upload comes before zoxp_update in the frame
    zox_system_1(
        render_texture_size_system,
        zoxp_render,
        [in] rendering.TextureSize,
        [in] rendering.TextureGPULink,
        [none] cameras.RenderTexture,
        [none] layouts.LayoutSizeUpdate,
        [none] !core.Initialize,
    );
    zox_system_1(
        render_texture_initialize_system,
        zoxp_gpu_upload,
        [in] rendering.TextureSize,
        [in] rendering.TextureGPULink,
        [none] cameras.RenderTexture,
        [none] rendering.RenderTextureDirty,
        [none] !core.Initialize,
        [none] !core.PreInitialize,     // its texture is made the frame after (Initialize)
    );
}
