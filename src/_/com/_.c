// NOTE: Core components for entire engine!
// General
#pragma push_macro("zox_id_linkage")
#ifdef zox_split_ids
#undef zox_id_linkage
#define zox_id_linkage extern
#endif
#include "ids.c"
#pragma pop_macro("zox_id_linkage")
// Basic node states
// zoxc_byte(Active);
zoxc_double(DeactivateDelay);
zoxc_byte(GenericEvent);
zoxc_byte(SpawnChance);
zoxc_byte(Count);           // how many, generic (i.e. a sprinkle node's dots)
zoxc_byte(Busy);
zoxc_byte(Ready);
zoxc_state(Generate);
zoxc_double(DiedTime);
zoxc_listener(InitializeEvent, 32, ecs*, entity);
// identitys
zoxc_int(ID);
zoxc_lint(Seed);
zoxc_fixed_string(ZoxName, 64);
// time events
// used for editor
zoxc_byte(EntityDirty);
zoxc_entity(Target);         // the entity it targets: a camera its character, a pointer its ui, an npc who it sees
zoxc_entity(ComponentTarget);
zoxc_byte(ComponentType);
// Measurements
zoxc_byte(Radius);
zoxc_byte(Height);
zoxc_float2(Size2);
zoxc_float3(Size3);
zoxc_int2(PixelSize);
// Arrays
zoxc_double(DoubleDataMax);
zoxc_arrayd(DoubleData, double)
#define zox_load_none 0
#define zox_load_begin 1
#define zox_load_done 2
byte zox_tst_remove_deactivates = 0;
// Trigers
zoxc_state(TriggerActionA);
zoxc_state(TriggerActionB);
zoxc_state(TriggerActionE);

void zox_components_core(ecs* world) {
    // General - zoxd_nf_tag
    zoxd_tag(ZoxSystem);
    zoxd_tag_event(Disabled);
    zoxd_tag_event(Dead);
    zoxd_tag_event(PreDeath);
    zoxd_tag_event(DeathDirty);
    zoxd_tag_event(BuildDisabled);
    zoxd_tag(DebugEntity);
    zoxd_tag_event(Initialize);
    zoxd_tag_event(Run);
    zoxd_tag_event(Generating);
    zoxd_tag_event(PreInitialize);
    zoxd_nf_tag(Dirty);
    zoxd_tag_event(Refresh);
    zoxd_tag_event(Update);
    // Basic node states
    zoxd_tag_event(TriggerBegin);
    zoxd_tag_event(Begin);
    zoxd_tag_event(TriggerEnd);
    zoxd_tag_event(End);
    zoxd_tag_event(TriggerExit);
    zoxd_tag_event(Exit);
    // Events
    zoxd(InitializeEvent);
    zoxd_inherited(InitializeEvent);
    // Data
    zoxd_double(DeactivateDelay);
    zoxd_byte(GenericEvent);
    zoxd_byte(SpawnChance);
    zoxd_byte(Count);
    zoxd_float(Rate);
    zoxd_byte(Busy);
    zoxd_byte(Ready);
    zoxd_state(Generate);
    zoxd_nf_link(SystemLink);
    zoxd_double(DiedTime);
    // ids
    zoxd_int(ID);
    zoxd_lint(Seed);
    zoxd_fixed_string(ZoxName);
    // timed
    zoxd_tag(DestroyInFrame);
    // editor
    zoxd_byte(EntityDirty);
    zoxd_entity(Target);
    zoxd_entity(ComponentTarget);
    zoxd_byte(ComponentType);
    // Measurements
    zoxd_byte(Radius);
    zoxd_byte(Height);
    zoxd_float(RadiusFloat);
    zoxd_float(HeightFloat);
    zoxd_float2(Size2);
    zoxd_float3(Size3);
    zoxd_int2(PixelSize);
    // Arrays
    zoxd_double(DoubleDataMax);
    zoxd_arrayd(DoubleData);
    // Triggers
    zoxd_state(TriggerActionA);
    zoxd_state(TriggerActionB);
    zoxd_state(TriggerActionE);
}
