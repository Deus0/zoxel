#include "uniform.c"
#include "buffers.c"
#include "material.c"
#include "texture.c"
#include "settings.c"
#include "viewport.c"
#include "ubo.c"
#include "points.c"
#include "lines.c"
#include "attributes.c"
#include "shaders.c"
#include "compute.c"

byte test_graphics() { return EXIT_SUCCESS; }

static inline void zox_gpu_reset_fbo() { }
static inline void zox_gpu_set_hdr_output(byte asked) { (void) asked; }
static inline byte zox_gpu_hdr_output_supported() { return 0; }
static inline byte check_opengl_error_unlogged() { return 0; }
static inline int zox_gpu_error_bits() { return 0; }