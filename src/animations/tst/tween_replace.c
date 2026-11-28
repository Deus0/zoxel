// tst: tween_replace, a new tween of a target's float ends one still running on it (ins/_.c lerp_float_end_running)
//  - a slow tween to 1 over 4s, then a quick one to 5 over 0.5s: sampled past both ends, the value is the quick one's
//  - before: both ran, the slow one ended last and its 1 won (pausing just after a resume: the camera's vignette and
//    blur went back to the game's while paused, play test 2026-11-28)
static void zox_tst_tween_replace_check(ecs* world) {
    const double start = 100;
    const entity target = zox_new();
    zox_setv(target, AnimateSourceFloat, 0);
    const entity slow = zox_lerp_float_ins(target, AnimateSourceFloat, 0, 1, 4);
    zox_setv(slow, AnimationStartTime, start);
    zox_tst_animation_run_at(world, zox_id(lerp_float_system), start + 0.5);
    const entity quick = zox_lerp_float(target, AnimateSourceFloat, 5, 0.5);
    zox_setv(quick, AnimationStartTime, start + 0.5);
    zox_tst_check(zox_has(slow, AnimationEnded), "the slow tween is still running under the quick one");
    // the quick one ends, then past where the slow one would have
    zox_tst_animation_run_at(world, zox_id(lerp_float_system), start + 1.1);
    zox_tst_animation_run_at(world, zox_id(lerp_float_system), start + 2);
    zox_tst_animation_run_at(world, zox_id(lerp_float_system), start + 5);
    const float value = zox_getv(target, AnimateSourceFloat);
    zox_tst_check(fabsf(value - 5) < 0.001f, "the float is [%.3f], not the latest tween's 5", value);
}
