#pragma push_macro("zox_id_linkage")
#ifdef zox_split_ids
#undef zox_id_linkage
#define zox_id_linkage extern
#endif
#include "ids.c"
#pragma pop_macro("zox_id_linkage")

void zox_components_transforms3(ecs* world) {
    zoxd_tag(EulerOverride);
    zoxd_tag(CameraTransform);
    zoxd_float3(Position3D);
    zoxd_float4(Rotation3D);
    zoxd_float3(Scale3);
    zoxd(Matrix);
    zoxd_float3(Euler);
    zoxd_float2(EulerLimitX);
    zoxd_float2(EulerLimitZ);
    zoxd_float3(LocalPosition3D);
    zoxd_float4(LocalRotation3D);
    zoxd_float3(LocalScale3);
    // Others
    zoxd_float3(Bounds3D);
    zoxd_float6(Position3DBounds);
    zoxd_byte(Transform3Dirty);
}
