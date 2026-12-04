// tst: sleep_regen, sleeping and combat multiply regeneration by their settings, without a bed or game
byte zox_tst_sleep_regen_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_sleep_regen_check(ecs* world) {
    (void) world;
    const float awake = stat_regen_modified(regen_rate, 0, 0);
    const float asleep = stat_regen_modified(regen_rate, 1, 0);
    const float asleep_in_combat = stat_regen_modified(regen_rate, 1, 1);
    zox_log("[tst] sleep_regen awake [%.2f] asleep [%.2f] asleep in combat [%.2f]", awake, asleep, asleep_in_combat);
    zox_tst_check(awake == regen_rate, "awake regen was [%.3f], expected [%.3f]", awake, regen_rate);
    zox_tst_check(asleep == regen_rate * sleep_regen_mul,
        "asleep regen was [%.3f], expected [%.3f]", asleep, regen_rate * sleep_regen_mul);
    zox_tst_check(asleep_in_combat == regen_rate * sleep_regen_mul * combat_regen_mul,
        "asleep combat regen was [%.3f], expected [%.3f]", asleep_in_combat,
        regen_rate * sleep_regen_mul * combat_regen_mul);
}
