extern byte is_chunk_lights_busy(ecs*, entity);

byte is_chunk_busy(ecs* world, entity chunk) {
#ifdef zox_safety_checks
    if (!zox_valid(chunk)) {
        return 0;
    }
#endif
    return zox_getv(chunk, Busy) || (zox_is_slow_updates < 2 && is_chunk_lights_busy(world, chunk));
}
