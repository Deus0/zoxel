// A chunk's lights and voxels at a mesh's depth with a voxel of border from its 26 neighbours, flattened once a
//  mesh (octree_fill_grid): a face then indexes its 9 lights and 4 solids, it walked a tree and took a lock for
//  each (13 a face, thousands of faces a chunk), doc/tech/octrees.md
//  - smooth lighting (sys/build_smooth.c) and gpu meshing (fun/gpu.c, the shader reads the same grid) use it
typedef struct {
    voxel_borders borders;
    byte* lights;
    byte* voxels;
    int length;         // the chunk's voxels a side at depth, + 2
    byte present[27];   // which of the 27 chunks have lights, a missing one reads as past the world
    byte voxels_present[27];    // which have voxels, a missing one is air (gpu meshing culls faces into it)
    byte use_neighbor_depths;
    byte voxel_depths[27];      // a neighbour can draw just its root (depth 0)
    const LightOctree** block_lights;   // the 27's blocks' light (fetch_nearby_block_lights), NULL none
    byte block_apart;   // blocks' light kept in its own grid (block), else the brighter of it and the sky's in lights
    byte* block;        // blocks' light (block_apart), NULL while none of the 27 has any; 0 where none
} smooth_grid;

// a tree with light in it: not one closed node at darklight (blocks' light in a chunk without emitters)
static inline byte smooth_grid_lit(const LightOctree* lights) {
    return lights && (lights->ptr || lights->value > darklight);
}

#define smooth_grid_depth_max 5

static inline byte smooth_grid_fill(
    smooth_grid* grid,
    const LightOctree** lights,
    spinlock** lights_locks,
    const VoxelNode** voxels,
    spinlock** voxels_locks,
    byte depth)
{
    if (depth > smooth_grid_depth_max) {
        return 0;
    }
    const int size = octree_size(depth);
    grid->length = size + 2;
    const size_t cells = (size_t) grid->length * grid->length * grid->length;
    // a pad after each (calloc): gpu meshing uploads whole uints (gpu_mesh_grid_bytes, depth 0's 27 is 28)
    const size_t padded = (cells + 3) & ~(size_t) 3;
    grid->lights = calloc(padded * 2, 1);
    if (!grid->lights) {
        return 0;
    }
    grid->voxels = grid->lights + padded;
    byte* block_temp = NULL;
    for (sbyte z = -1; z <= 1; z++)
    for (sbyte y = -1; y <= 1; y++)
    for (sbyte x = -1; x <= 1; x++) {
        const byte i = OCTREE_INDEX(x, y, z);
        const int3 origin = { x * size + 1, y * size + 1, z * size + 1 };
        grid->present[i] = lights[i] && lights_locks[i];
        if (grid->present[i]) {
            spin_lock(lights_locks[i]);
            octree_fill_grid(lights[i], sizeof(LightOctree), octree_type_offset_LightOctree, 0, depth, int3_zero, origin,
                grid->lights, grid->length, 1);
            // blocks' light (only chunks with some): its own grid, or the brighter of it and the sky's
            const LightOctree* glow = grid->block_lights ? grid->block_lights[i] : NULL;
            if (smooth_grid_lit(glow)) {
                byte** block_grid = grid->block_apart ? &grid->block : &block_temp;
                if (!*block_grid) {
                    *block_grid = calloc(padded, 1);
                }
                byte* block = *block_grid;
                if (block) {
                    octree_fill_grid(glow, sizeof(LightOctree), octree_type_offset_LightOctree, 0, depth, int3_zero, origin,
                        block, grid->length, 1);
                    if (!grid->block_apart) {
                        // the fill overwrites the chunk's clipped region, including its border cells
                        const int n = grid->length;
                        const int x0 = x < 0 ? 0 : origin.x, x1 = x > 0 ? n : origin.x + size;
                        const int y0 = y < 0 ? 0 : origin.y, y1 = y > 0 ? n : origin.y + size;
                        const int z0 = z < 0 ? 0 : origin.z, z1 = z > 0 ? n : origin.z + size;
                        for (int gx = x0; gx < x1; gx++)
                        for (int gy = y0; gy < y1; gy++)
                        for (int gz = z0; gz < z1; gz++) {
                            const int c = (gx * n + gy) * n + gz;
                            if (block[c] > grid->lights[c]) {
                                grid->lights[c] = block[c];
                            }
                        }
                    }
                }
            }
            spin_unlock(lights_locks[i]);
        }
        grid->voxels_present[i] = voxels[i] && voxels_locks[i];
        if (grid->voxels_present[i]) {
            spin_lock(voxels_locks[i]);
            const byte stop = grid->use_neighbor_depths && i != OCTREE_INDEX(0, 0, 0) && grid->voxel_depths[i] < depth ?
                grid->voxel_depths[i] : depth;
            octree_fill_grid_stop(voxels[i], sizeof(VoxelNode), octree_type_offset_VoxelNode, 0, depth, int3_zero, origin,
                grid->voxels, grid->length, 0, stop);
            spin_unlock(voxels_locks[i]);
        }
    }
    free(block_temp);
    return 1;
}

// Unloading a neighbour removes its geometry from the stream, but does not remove the terrain that
// shaded this face. Keep the one-cell lighting halo until the neighbour supplies fresh samples.
static inline void smooth_grid_keep_border(smooth_grid* grid, GridBorderSamples* cache, uint previous) {
    const int n = grid->length;
    const int size = n - 2;
    const int samples = n * n * n - size * size * size;
    // each slot its light and voxel, then (its second half) its blocks' light: a lamp's light at a chunk's edge kept too
    if (cache->length != samples * 2) {
        resize_GridBorderSamples(cache, samples * 2);
        previous = 0;
    }
    if (!cache->value || cache->length != samples * 2) {
        return;
    }
    int slot = 0;
    uint restored = 0;
    for (int x = 0; x < n; x++)
    for (int y = 0; y < n; y++) {
        const int dx = (x == n - 1) - (x == 0);
        const int dy = (y == n - 1) - (y == 0);
        // An interior column contributes only its two ends.
        const int stride = dx || dy ? 1 : n - 1;
        for (int z = 0; z < n; z += stride) {
            const int dz = (z == n - 1) - (z == 0);
            const byte j = OCTREE_INDEX(dx, dy, dz);
            const int i = (x * n + y) * n + z;
            if (!grid->present[j] && (previous & (1u << j))) {
                grid->lights[i] = (byte) cache->value[slot];
                grid->voxels[i] = cache->value[slot] >> 8;
                const byte block = (byte) cache->value[samples + slot];
                if (block && grid->block_apart && !grid->block) {
                    grid->block = calloc(((size_t) n * n * n + 3) & ~(size_t) 3, 1);
                }
                if (grid->block) {
                    grid->block[i] = block;
                }
                restored |= 1u << j;
            } else {
                cache->value[slot] = grid->lights[i] | ((ushort) grid->voxels[i] << 8);
                cache->value[samples + slot] = grid->block ? grid->block[i] : 0;
            }
            slot++;
        }
    }
    for (byte j = 0; j < 27; j++) {
        grid->present[j] |= (restored >> j) & 1;
    }
}

// a mesh's borders with the 6 beside it, as cpu sides meet them (build_voxel_sides), after smooth_grid_fill (only its
//  voxels change, lights stay):
//  - drawn finer: use the same touching-layer and partial-face rules as the CPU mesh
//  - open (chunk_side_open, unsettled): its cells are air, every face into it shows
//  - hides: a voxel's, 1 if it hides the mesh's faces (block_material_hides), air's 0
static inline void smooth_grid_borders(
    smooth_grid* grid,
    const VoxelNode** voxels,
    spinlock** voxels_locks,
    byte depth,
    const byte* hides)
{
    for (byte direction = 0; direction < 6; direction++) {
        const byte axis = direction / 2, positive = direction % 2;
        const sbyte s = positive ? 1 : -1;
        const byte j = OCTREE_INDEX(axis == 0 ? s : 0, axis == 1 ? s : 0, axis == 2 ? s : 0);
        const byte drawn = grid->voxel_depths[j];
        if (!grid->voxels_present[j] || drawn <= depth) {
            continue;
        }
        const byte open = drawn == chunk_side_open;
        if (!open) spin_lock(voxels_locks[j]);
        voxel_border_fill(grid->voxels, &grid->borders, voxels[j], depth, drawn, direction, hides);
        if (!open) {
            spin_unlock(voxels_locks[j]);
        }
    }
}

