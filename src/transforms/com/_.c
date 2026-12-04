#pragma push_macro("zox_id_linkage")
#ifdef zox_split_ids
#undef zox_id_linkage
#define zox_id_linkage extern
#endif
#include "ids.c"
#pragma pop_macro("zox_id_linkage")

void zoxd_components_transforms(ecs* world) {
    zoxd_tag(DisableTransform);
    zoxd_tag(DisableParentTransform);
    zoxd_nf_tag(DisableParentScale);
    zoxd_tag(StaticTransform);
    zoxd_tag(IgnoreParentRotation);
    zoxd_float(Scale1);
    zoxd_float(LocalScale1);
    zoxd(TransformMatrix);
    // As we use this for quick checks
    // zox_dont_fragment(IgnoreParentRotation);
}