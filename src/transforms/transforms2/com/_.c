zoxc_float2(Position2);
zoxc_float2(LocalPosition2);
zoxc_float2(Scale2);
zoxc_float2(LocalScale2);
#pragma push_macro("zox_id_linkage")
#ifdef zox_split_ids
#undef zox_id_linkage
#define zox_id_linkage extern
#endif
#include "ids.c"
#pragma pop_macro("zox_id_linkage")
// Lines
typedef struct {
    float2 start;
    float2 end;
} LinePoints2;
zoxc_custom(LinePoints2);
typedef struct {
    float2 start;
    float2 end;
} LocalLinePoints2;
zoxc_custom(LocalLinePoints2);

void zox_components_transforms2(ecs* world) {
    zoxd_float2(Position2);
    zoxd_float2(LocalPosition2);
    zoxd_float2(Scale2);
    zoxd_float2(LocalScale2);
    zoxd_float(Rotation2);
    zoxd_float(LocalRotation2);
    zoxd(LinePoints2);
    zoxd(LocalLinePoints2);
}
