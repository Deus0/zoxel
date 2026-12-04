#include "angles.c"
uint hash_constant = 0x5bd1e995;

#define degrees_to_radians (M_PI * 2) / 360.0f
#define radians_to_degrees 360.0f / (M_PI * 2)

#define frustum_epsilon 0.01   // 0 | 0.01f