// a crack vox and its chunk hand a block over without a gap (else the block flickered out as it was hit or healed: a
//  few frames between one stopping drawing it and the other starting)
//  - hit: the chunk leaves the voxel out (VoxelDrawn) only once its crack vox is meshed and showing
//  - healed: its crack vox stays (Busy: 1 till its chunk starts meshing, 2 till it's done) till the chunk draws the
//      block again, then goes
//  - both drawing it a frame or two: the crack vox a hair bigger (prefab_block_crack's Scale1), no z fighting

// is a chunk meshing: its voxels changed, on their way to its meshes, or a shown mesh building or uploading
static inline byte block_crack_chunk_meshing(ecs* world, entity chunk) {
    return zox_has(chunk, VoxelNodeDirty) || zox_has(chunk, VoxelNodePostDirty) || zox_has(chunk, ChunkUpdate) ||
        chunk_meshes_loading(world, chunk);
}

// a crack vox meshed and showing: its block's voxel handed to it
void block_crack_shown_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MeshRenderCount);
    zox_sys_in(ModelFrame);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshRenderCount, count);
        zox_sys_i(ModelFrame, shown);
        if (!count->value || shown->value == 255) {
            continue;
        }
        const entity block = zox_get_parent(world, e);
        if (!zox_valid(block) || !zox_has(block, WorldBlock) || zox_has(block, VoxelDrawn)) {
            continue;
        }
        const entity chunk = zox_get_parent(world, block);
        if (!zox_valid(chunk)) {
            continue;
        }
        const byte3 position = zox_getv(block, VoxelLocalPosition);
        zox_add(block, VoxelDrawn);
        if (!zox_has(chunk, VoxelsDrawn)) {
            zox_add(chunk, VoxelsDrawn);
        }
        voxel_drawn_dirty(world, chunk, position);
    }
    zox_sys_on_end();
} zoxd_system(block_crack_shown_system);

// a healed block's crack vox (Busy, under its chunk now): gone once its chunk has meshed the block again
void block_crack_handoff_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Busy);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Busy, stage);
        const entity chunk = zox_get_parent(world, e);
        if (!zox_valid(chunk) || stage->value == 0 || stage->value == 3) {
            continue;
        }
        const byte meshing = block_crack_chunk_meshing(world, chunk);
        if (stage->value == 1 && meshing) {
            stage->value = 2;
        } else if (stage->value == 2 && !meshing) {
            stage->value = 3;
            zox_add(e, DestroyInFrame);     // the chunk draws it again
        }
    }
    zox_sys_on_end();
} zoxd_system(block_crack_handoff_system);
