// tst: character_light, the real system reads hand-set sky and block light at a character's head, easing to it
//  - separate head and middle values, a head above the chunk falling back to the middle, dark then lit again
//  - a bare character and chunk, no realm, player, terrain generation or wall-clock waits
//  - run: bash bsh/tst.sh character_light
byte zox_tst_character_light_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_character_light_check(ecs* world) {
    const byte depth = 1;
    const byte3 middle = { 0, 0, 0 }, head = { 0, 1, 0 };
    const entity chunk = zox_new();
    zox_setv(chunk, NodeDepth, depth);
    zox_setv(chunk, BlockScale, 1);
    zox_setv(chunk, Position3D, float3_zero);
    zox_setv(chunk, LightLock, 0);
    zox_set(chunk, LightOctree, { .value = darklight });
    zox_set(chunk, BlockLightOctree, { .value = darklight });
    set_LightOctree(zox_getm(chunk, LightOctree), depth, head, 255);
    set_LightOctree(zox_getm(chunk, BlockLightOctree), depth, head, 51);
    set_LightOctree(zox_getm(chunk, BlockLightOctree), depth, middle, 128);
    const float3 at = { 0.5f, 0.5f, 0.5f };
    const float3 above = { 0.5f, 1.5f, 0.5f };
    const float sampled = character_light_of(world, chunk, at, zox_light_sky);
    const float block_sampled = character_light_of(world, chunk, at, zox_light_block);
    const float fallback = character_light_of(world, chunk, above, zox_light_sky);
    const entity character = zox_new();
    zox_add(character, Character3);
    zox_setv(character, Position3D, at);
    zox_setv(character, Brightness, 0);
    zox_setv(character, BlockBrightness, 0);
    zox_link(world, character, ChunkLink, chunk);
    const double previous_dt = zox_delta_time;
    zox_delta_time = 1;
    zox_run(world, zox_id(character_light_system));
    const float lit = zox_getv(character, Brightness);
    const float block_lit = zox_getv(character, BlockBrightness);
    set_LightOctree(zox_getm(chunk, LightOctree), depth, head, 0);
    set_LightOctree(zox_getm(chunk, BlockLightOctree), depth, head, 0);
    zox_run(world, zox_id(character_light_system));
    const float dark = zox_getv(character, Brightness);
    const float block_dark = zox_getv(character, BlockBrightness);
    set_LightOctree(zox_getm(chunk, LightOctree), depth, head, 255);
    set_LightOctree(zox_getm(chunk, BlockLightOctree), depth, head, 51);
    zox_run(world, zox_id(character_light_system));
    const float again = zox_getv(character, Brightness);
    zox_delta_time = previous_dt;
    zox_log("[tst] character_light sampled [%.2f] block [%.2f] fallback [%.2f], lit [%.2f] dark [%.2f] again [%.2f]",
        sampled, block_sampled, fallback, lit, dark, again);
    zox_tst_check(fabsf(sampled - 1) < 0.0001f, "the head's sky light was [%.3f]", sampled);
    zox_tst_check(fabsf(block_sampled - 51.0f / 255.0f) < 0.0001f, "the head's block light was [%.3f]", block_sampled);
    zox_tst_check(fabsf(fallback - 1) < 0.0001f, "a head above the chunk didn't use its middle's light [%.3f]", fallback);
    zox_tst_check(lit > 0.99f && fabsf(block_lit - 51.0f / 255.0f) < 0.0001f,
        "the system didn't read both channels [%.3f] [%.3f]", lit, block_lit);
    zox_tst_check(dark == 0 && block_dark == 0, "the character stayed lit in darkness [%.3f] [%.3f]", dark, block_dark);
    zox_tst_check(again > 0.99f, "the character didn't light again [%.3f]", again);
}

void zox_tsts_character_light(ecs* world) {
    zox_tst_add("character_light", zox_tst_character_light_ready, zox_tst_character_light_check, 30);
    zox_tst_set_setup("character_light", zox_tst_world_setup, 1);
}
