// tst: canvas_fade, a transition replaces a running half-fade without letting its old tween move the next frame
entity zox_tst_cf_overlay = 0;

byte zox_tst_canvas_fade_ready(ecs* world) {
    const entity canvas = zox_new();
    zox_tst_cf_overlay = zox_ins(world, prefab_canvas_overlay);
    zox_set_parent(world, zox_tst_cf_overlay, canvas);
    zox_setv(zox_tst_cf_overlay, Alpha, 0.6f);
    zox_setv(zox_tst_cf_overlay, AnimationState, zox_animate_alpha);
    trigger_canvas_fade_transition(world, canvas, 1, 1);
    return 1;
}

void zox_tst_canvas_fade_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_valid(zox_tst_cf_overlay), "no overlay");
    if (!zox_valid(zox_tst_cf_overlay)) {
        return;
    }
    zox_tst_check(zox_getv(zox_tst_cf_overlay, AnimationState) == zox_animation_waiting,
        "the old alpha tween stayed active during the transition handoff");
    zox_tst_check(fabsf(zox_getv(zox_tst_cf_overlay, AnimateSourceFloat) - 0.6f) < 0.0001f,
        "the transition didn't start from the overlay's current alpha");
    zox_tst_check(zox_getv(zox_tst_cf_overlay, AnimationIndex) == 0, "the transition didn't restart its sequence");
}
