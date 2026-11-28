// a dialogue window's body sized (resized, or its canvas was): its speech's box fits it again, inside its margins, and
//  the line said is wrapped to it again, typed out as far as it was
void dialogue_ui_layout_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity body = it->entities[i];
        const entity e = zox_get_parent(world, body);
        if (!zox_valid(e) || !zox_has(e, DialogueUI)) {
            continue;
        }
        // its text is spawned with it, deferred: the body's first layout can come before its components
        const entity text_ui = zox_get_link(world, e, DialogueLabel);
        if (!zox_valid(text_ui) || !zox_has(text_ui, LayoutSize) || !zox_has(body, LayoutSize)) {
            continue;
        }
        const int margin = dialogue_text_margin * ui_scale;     // as its spawn's
        const int2 box = int2_sub(zox_getv(body, LayoutSize), int2_single(2 * margin));
        if (int2_equals(box, zox_getv(text_ui, LayoutSize))) {
            continue;
        }
        zox_setv(text_ui, LayoutSize, box);
        const entity process = zox_get_link(world, e, DialogueProcess);
        const entity node = zox_valid(process) ? zox_get_link(world, process, CurrentNodeLink) : 0;
        if (!zox_valid(node) || !zox_has(node, SpeechNode) || !zox_has(node, DialogueText)) {
            continue;
        }
        char wrapped[512];
        dialogue_text_wrap(world, text_ui, zox_getv(node, DialogueText), wrapped, sizeof(wrapped));
        set_TargetText(world, text_ui, wrapped);
        // as far as it was typed, the rest typed on
        zox_muter(text_ui, TextData, data);
        const uint typed = int_min(data->length, strlen(wrapped));
        set_zext_cut(data, wrapped, typed);
        zox_add(text_ui, Refresh);
        if (typed < strlen(wrapped) && !zox_getv(text_ui, AnimateTextBegin)) {
            zox_setv(text_ui, AnimateTextBegin, zox_current_time);
        }
    }
}
