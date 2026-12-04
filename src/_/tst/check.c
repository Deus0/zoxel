#pragma once

#define zox_tst_check(cond, ...) {\
    zox_tst_checks++;\
    if (!(cond)) {\
        zox_tst_fails++;\
        zox_loge("[tst] FAIL: " __VA_ARGS__);\
    }\
}

extern int zox_tst_checks, zox_tst_fails;
extern const char* zox_tst_waiting;
#ifdef zox_tests
float zox_tst_maths_error4(float4 a, float4 b);
#endif
