// voxels drawn by entities of their own (VoxelDrawn, a cracked block's vox): air in a chunk's mesh grid at full detail
//  - its own faces aren't the chunk's (its entity draws it), its neighbours' faces into it are (its model can have holes,
//      a cracked block crumbling)
//  - the chunk keeps the voxel: collisions, light and saves are as before, giving it back is a remesh
//  - a grid's cells are (x * length + y) * length + z, a chunk's corner at origin (build_grid.c, smooth_grid.c)

// a chunk's drawn voxels in a grid, the chunk's corner at origin, only while the grid is at its full detail
static inline void voxel_grid_hide_drawn(ecs* world, entity chunk, int3 origin, byte depth, byte* grid, int length) {
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelsDrawn) || depth != zox_getv(chunk, NodeDepth)) {
        return;
    }
    iter it = zox_children(world, chunk);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (!zox_has(e, VoxelDrawn) || !zox_has(e, VoxelLocalPosition)) {
                continue;
            }
            const byte3 p = zox_getv(e, VoxelLocalPosition);
            const int x = origin.x + p.x, y = origin.y + p.y, z = origin.z + p.z;
            if (x >= 0 && y >= 0 && z >= 0 && x < length && y < length && z < length) {
                grid[(x * length + y) * length + z] = 0;
            }
        }
    }
}

// a chunk's voxel handed to an entity to draw (VoxelDrawn), or given back: its chunk, and a neighbour it borders, mesh
//  again (VoxelNodeDirty, as an edit)
static inline void voxel_drawn_dirty(ecs* world, entity chunk, byte3 position) {
    if (!zox_valid(chunk)) {
        return;
    }
    zox_add(chunk, VoxelNodeDirty);
    if (!zox_has(chunk, ChunkNeighbors) || !zox_has(chunk, NodeDepth)) {
        return;
    }
    const int last = octree_size(zox_getv(chunk, NodeDepth)) - 1;
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    const byte edges[6] = { position.x == 0, position.x == last, position.y == 0, position.y == last, position.z == 0,
        position.z == last };
    for (byte d = 0; d < 6; d++) {
        if (edges[d] && zox_valid(neighbors->value[d])) {
            zox_add(neighbors->value[d], VoxelNodeDirty);
        }
    }
}

// a voxel no longer drawn by its entity (its VoxelDrawn removed, or it deleted: healed, broken, despawned with its
//  chunk's vodes): its chunk draws it again (a cleanup here, so no path that deletes it has to know)
void voxel_drawn_removed(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelLocalPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxelLocalPosition, position);
        voxel_drawn_dirty(world, zox_get_parent(world, e), position->value);
    }
}
