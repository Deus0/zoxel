// a crack vox's frames (the cracks: textures gen/crack.c): its own model's voxels (its CloneVoxLink's), cracked where
//  its cracks reach by the frame, some of its crack lines' voxels gone (its crumble), all of it black on its last
//  - past its last frame it pops: more of it gone each frame till none is left (zox_vox_crack_pop frames)
#define zox_vox_crack_pop 4             // frames past the last it takes to fall apart

static const color_rgb vox_crack_color = { 12, 9, 8 };

// a voxel at a frame (frames: its count before it pops): its own value, the crack colour (crack_value) or gone
//  - line: the frame its crack line reaches it (its crumble can take it), widened: the frame the widening does
static inline byte vox_crack_voxel(byte value, byte line, byte widened, int index, byte frame, byte frames, byte crumble,
    byte crack_value, uint seed)
{
    if (!value) {
        return 0;
    }
    const float roll = vox_crack_random(seed, index, 0, 9);
    if (frame >= frames) {
        // popping: more gone each frame, all by its last
        const float gone = (frame - frames + 1) / (float) zox_vox_crack_pop;
        if (roll < gone) {
            return 0;
        }
    }
    if (line <= frame) {
        return roll < crumble / 255.0f ? 0 : crack_value;
    }
    return widened <= frame ? crack_value : value;
}

// its colours: its own, the crack colour after them
static inline void vox_crack_colors(color_rgb* colors, const color_rgb* source, int count) {
    memcpy(colors, source, count * sizeof(color_rgb));
    colors[count] = vox_crack_color;
}

// the frame a vox shows its cracks at, written into its voxels and colours from its source's (its own model's)
void vox_crack_frame(VoxelNode* voxels, ColorRGBs* colors, const VoxelNode* source, const ColorRGBs* source_colors,
    const byte* cracks, byte depth, byte frame, byte frames, byte crumble, uint seed)
{
    const int length = octree_size(depth);
    const int count = int_min(source_colors->length, 254);
    if (colors->length != count + 1) {
        resize_ColorRGBs(colors, count + 1);
    }
    if (!colors->value) {
        return;
    }
    vox_crack_colors(colors->value, source_colors->value, count);
    byte* widened = malloc(length * length * length);
    if (!widened) {
        return;
    }
    vox_crack_widen(cracks, widened, length, frames);
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++)
    for (int z = 0; z < length; z++) {
        const byte3 at = { x, y, z };
        const int index = vox_crack_index(length, x, y, z);
        const byte value = vox_crack_voxel(getv_VoxelNode(source, depth, at), cracks[index], widened[index], index, frame,
            frames, crumble, (byte) (count + 1), seed);
        set_VoxelNode(voxels, depth, at, value);
    }
    free(widened);
    optimize_reduce_VoxelNode(voxels);
}
