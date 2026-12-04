#pragma once

extern unsigned char is_verbose;
extern unsigned int zox_log_errors_count;
void zox_log_prefix(const char*, const char*, const char*, ...);

#define zox_log_colors_reset    "\x1b[0m"
#define zox_log_colors_red      "\x1b[31m"
#define zox_log_colors_green    "\x1b[32m"
#define zox_log_colors_yellow   "\x1b[33m"
#define zox_log_colors_blue     "\x1b[34m"
#define zox_log_colors_cyan     "\x1b[36m"

#ifdef zox_logs

    #define zox_log(...) \
        zox_log_prefix(NULL, "", __VA_ARGS__);

    #define zox_logw(...) \
        zox_log_prefix(zox_log_colors_yellow, "[WARNING] ", __VA_ARGS__);

    #define zox_loge(...) \
        { zox_log_errors_count++; zox_log_prefix(zox_log_colors_red, "[ERROR] ", __VA_ARGS__); }

    #define zox_log_errno(format, ...) \
        zox_log(format ": [%s]", __VA_ARGS__, strerror(errno))

    // details for debugging: only with --verbose (or a zox_verbose build), the default log stays short
    #define zox_logv(...) \
        { if (is_verbose) zox_log_prefix(NULL, "", __VA_ARGS__); }

#else
    // never run, its arguments still count as used (no unused variable warnings), the compiler drops it
    #define zox_log(...) { if (0) zox_log_prefix(NULL, "", __VA_ARGS__); }
    #define zox_logv(...) zox_log(__VA_ARGS__)
    #define zox_logw(...) zox_log(__VA_ARGS__)
    #define zox_loge(...) zox_log(__VA_ARGS__)
    #define zox_log_errno(format, ...) { }
#endif
