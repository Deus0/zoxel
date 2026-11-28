// a cracking vox (fun/crack.c): its shown frame (ModelFrame) a frame at a time towards its target (ModelFrameTarget, its
//  Rate a second: forwards as it's hit, back as it heals, on past its last to pop), each made from its own model's
//  voxels (its CloneVoxLink) and remeshed (VoxelNodeDirty)
//  - Count its frames before it pops, ModelFrame 255 nothing shown yet (its first shows its target at once)
//  - a new crack (VoxCracksDirty) makes the shown frame again
//  - popped: gone (DestroyInTime)
void vox_crack_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxCracks);
    zox_sys_in(ModelFrameTarget);
    zox_sys_in(Rate);
    zox_sys_in(Count);
    zox_sys_in(Seed);
    zox_sys_in(BlockCrumble);
    zox_sys_in(CloneVox);
    zox_sys_in(NodeDepth);
    zox_sys_out(ModelFrame);
    zox_sys_out(AnimationStart);
    zox_sys_out(VoxelNode);
    zox_sys_out(ColorRGBs);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxCracks, cracks);
        zox_sys_i(ModelFrameTarget, target);
        zox_sys_i(Rate, rate);
        zox_sys_i(Count, frames);
        zox_sys_i(Seed, seed);
        zox_sys_i(BlockCrumble, crumble);
        zox_sys_i(CloneVox, cloning);
        zox_sys_i(NodeDepth, depth);
        zox_sys_o(ModelFrame, shown);
        zox_sys_o(AnimationStart, stepped);
        zox_sys_o(VoxelNode, voxels);
        zox_sys_o(ColorRGBs, colors);
        const entity source = zox_get_link(world, e, CloneVoxLink);
        const int length = octree_size(depth->value);
        if (cloning->value || !zox_valid(source) || cracks->length != length * length * length) {
            continue;
        }
        byte show = zox_has(e, VoxCracksDirty);
        if (shown->value == 255) {
            shown->value = target->value;
            stepped->value = zox_current_time;
            show = 1;
        } else if (shown->value != target->value && rate->value > 0 &&
            zox_current_time - stepped->value >= 1.0 / rate->value)
        {
            stepped->value = zox_current_time;
            shown->value += shown->value < target->value ? 1 : -1;
            show = 1;
        }
        if (!show) {
            continue;
        }
        spinlock* other_locks[6] = { zox_octree_lock(world, source), NULL, NULL, NULL, NULL, NULL };
        spinlock* locked[7];
        const byte locked_count = zox_lock_voxel_trees(zox_octree_lock(world, e), other_locks, locked);
        vox_crack_frame(voxels, colors, zox_get(source, VoxelNode), zox_get(source, ColorRGBs), cracks->value,
            depth->value, shown->value, frames->value, crumble->value, (uint) seed->value);
        zox_unlock_voxel_trees(locked, locked_count);
        if (zox_has(e, VoxCracksDirty)) {
            zox_remove(e, VoxCracksDirty);
        }
        zox_add(e, VoxelNodeDirty);
        // popped: nothing left
        if (shown->value >= frames->value + zox_vox_crack_pop - 1 && !zox_has(e, DestroyInTime)) {
            zox_set(e, DestroyInTime, { 0.05 });
        }
    }
    zox_sys_on_end();
} zoxd_system(vox_crack_system);
