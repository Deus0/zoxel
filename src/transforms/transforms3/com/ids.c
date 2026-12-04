#include "../../../_/flecs/mcr/component_ids.c"

zox_tag(EulerOverride);
zox_tag(CameraTransform);
zoxc_float3(Position3D);
zoxc_float4(Rotation3D);     // A quaternion rotation
zoxc_float3(Scale3);          // A Non Uniform 3D Scale
zoxc(Matrix, float4x4);       // A matrix used for rendering
zoxc_float3(Euler);          // A rotation but kept in euler form
zoxc_float2(EulerLimitX);
zoxc_float2(EulerLimitZ);
zoxc_float3(LocalPosition3D);
zoxc_float4(LocalRotation3D);
zoxc_float3(LocalScale3);
// used for physics
zoxc_float3(Bounds3D);
zoxc_float6(Position3DBounds);
zoxc_byte(Transform3Dirty);
