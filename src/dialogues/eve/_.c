#include "look.c"
#include "layout.c"
// TODO: Add dialogue condition node

void zox_events_dialogues(ecs* world) {
    zox_observe(on_removed_dialogue_process, EcsOnRemove, [none] dialogues.DialogueProcess);
    // a window's body sized (window_layout adds it after it sets the size)
    zox_on_add(dialogue_ui_layout_event, [none] windows.WindowBody, [none] layouts.LayoutSizeDirty);
}
