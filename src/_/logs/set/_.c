// settings
#define zox_log_lengths 512
#define APPNAME "Zoxel"
#ifdef zox_verbose
unsigned char is_verbose = 1;
#else
unsigned char is_verbose = 0;
#endif
static unsigned char is_time_log_prefixes = 1;
// NOTE: Windows colors dont work
#if !defined(zox_windows) && !defined(zox_web)
    static unsigned char zox_logs_is_colors = 1;
#else
    static unsigned char zox_logs_is_colors = 0;
#endif
