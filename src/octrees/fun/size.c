// a model's size from its depth, scaled by a ratio (a depth 5 tree is 32 a side)
static inline byte3 get_scaled_size(
    byte depth,
    float3 ratio)
{
    return byte3_scale3f(
        byte3_single(octree_size(depth)),
        ratio);
}
