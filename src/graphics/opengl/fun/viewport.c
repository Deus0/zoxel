float4 zox_gl_clear_color;

static inline void zox_gpu_set_clear_color(float4 clear) {
    zox_gl_clear_color = clear;
    glClearColor(clear.x, clear.y, clear.z, clear.w);
}

// colour, depth and stencil cleared, each buffer by itself: a render camera's integer outline mask (colour attachment
//  1, rbo.c) is cleared on its own, and webgl refused a glClear with that attachment there, even while it wasn't
//  drawn to (a camera's first clear failed, its fbo just made)
static inline void zox_gpu_clear_buffers() {
#ifndef zox_gles2
    glClearBufferfv(GL_COLOR, 0, (const GLfloat*) &zox_gl_clear_color);
    glClearBufferfi(GL_DEPTH_STENCIL, 0, 1.0f, 0);
#else
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
#endif
}

static inline void zox_gpu_clear_viewport() {
    zox_gpu_clear_buffers();
}

// clears only a rect of the screen: glClear ignores the viewport, so a camera drawing to part of
// the screen (split screen, tst model_views) would wipe the cameras drawn before it
static inline void zox_gpu_clear_rect(
    float2 position,
    float2 size)
{
    glEnable(GL_SCISSOR_TEST);
    glScissor(position.x, position.y, size.x, size.y);
    zox_gpu_clear_buffers();
    glDisable(GL_SCISSOR_TEST);
}

static inline void zox_gpu_set_viewport(
    float2 position,
    float2 size)
{
    glViewport(position.x, position.y, size.x, size.y);
}

static inline void zox_gpu_scissor(const int4* rect) {
    if (rect) {
        glEnable(GL_SCISSOR_TEST);
        glScissor(rect->x, rect->y, rect->z, rect->w);
    } else {
        glDisable(GL_SCISSOR_TEST);
    }
}

// how a fragment's gl_FragCoord maps back to the viewport (shaders: (frag - xy) / zw is 0 to 1 across it, y up)
static inline float4 zox_gpu_frag_viewport(float2 position, float2 size) {
    return (float4) { position.x, position.y, size.x, size.y };
}
