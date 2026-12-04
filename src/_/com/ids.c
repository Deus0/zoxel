#include "../flecs/mcr/component_ids.c"

zox_tag(ZoxSystem);
zox_tag(Disabled);
zox_tag(Dead);
zox_tag(PreDeath);
zox_tag(DeathDirty);
zox_tag(BuildDisabled);
zox_tag(DebugEntity);
zox_tag(PreInitialize);
zox_tag(Initialize);
zox_tag(Run);
zox_tag(Generating);        // being made over frames, not done yet (i.e. a Model while its blueprint runs)
zox_tag(Dirty);     // an event: something changed (non fragmenting, observers react, dirty_cleanup_event removes it)
zox_tag(Refresh);   // for systems: becomes Update the frame after (fragmenting), i.e. texts, grids
zox_tag(Update);
zox_tag(TriggerBegin);
zox_tag(Begin);
zox_tag(TriggerEnd);
zox_tag(End);
zox_tag(TriggerExit);
zox_tag(Exit);
zoxc_float(Rate);           // how often a second, generic (i.e. a dot's Damage a second times this)
zox_tag(SystemLink);
zox_tag(DestroyInFrame);
zoxc_float(RadiusFloat);
zoxc_float(HeightFloat);
