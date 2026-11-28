// a damaged block's health (fun/block_health.c): its voxel's position in its chunk, its health and health regen stats
//  its children (the realm's, as a character's), its voxel drawn by its crack vox while it's hit (VoxelDrawn)
entity spawn_prefab_block_health(ecs* world) {
    zox_prefab();
    zox_prefab_name("block_health");
    zox_add(e, WorldBlock);
    zox_setv(e, VoxelLocalPosition, byte3_zero);
    return e;
}

// a damaged block's cracks: a vox (prefab_vox, drawn by itself) cloned from its block's model (spawn_block_vox), its
//  voxels cracking frame by frame (models: vox_crack_system), drawn in its voxel's place
entity spawn_prefab_block_crack(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("block_crack");
    zox_add(e, VoxMesh);
    zox_setv(e, CloneVox, 0);
    zox_setv(e, BlockIndex, 0);
    zox_setv(e, VoxelLocalPosition, byte3_zero);
    zox_setv(e, BlockBrightness, 0);
    zox_setv(e, VoxCracks, 0);
    zox_setv(e, ModelFrame, 255);   // nothing shown yet
    zox_setv(e, ModelFrameTarget, 0);
    zox_setv(e, Rate, block_crack_frame_rate);
    zox_setv(e, Count, block_crack_frames);
    zox_setv(e, Seed, 0);
    zox_setv(e, BlockCrumble, 0);
    zox_setv(e, AnimationStart, 0);
    return e;
}

entity prefab_block_health;
entity prefab_block_crack;

void zox_prefabs_vodes3(ecs* world) {
    prefab_block_health = spawn_prefab_block_health(world);
    prefab_block_crack = spawn_prefab_block_crack(world, prefab_vox);
}
