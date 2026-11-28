// a block's health changed (its stat's Dirty: a hit, block_damage_queue_system, or its regen, stat_regen_system):
//  its cracks head for the frame its damage picks, and once healed to full it's removed (its voxel unlinked, its
//  stats and cracks with it)
void block_health_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(StatValue);
    zox_sys_in(StatValueMax);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(StatValue, value);
        zox_sys_i(StatValueMax, max);
        const entity block = zox_get_parent(world, e);
        if (!zox_valid(block) || !zox_has(block, WorldBlock)) {
            continue;
        }
        if (value->value >= max->value) {
            remove_block_health(world, block);
            continue;
        }
        const entity crack = block_health_crack(world, block);
        if (zox_valid(crack)) {
            zox_setv(crack, ModelFrameTarget, block_crack_frame_at(value->value, max->value));
        }
    }
}
