#include "../interface.c"
// log implementation
#include "prefix.c"

int clear_logs() { return 0; }

// counts every logged error, tests use it to fail fast on error spam
unsigned int zox_log_errors_count = 0;
// live gpu object counts, for leak checks (tst heartbeat logs them)
int zox_gpu_buffers_live = 0;
int zox_gpu_textures_live = 0;
int zox_gpu_buffers_freed = 0;
int zox_gpu_shaders_live = 0;
int zox_gpu_programs_live = 0;
int zox_gpu_fbos_live = 0;
int zox_gpu_rbos_live = 0;
