// cracks in a vox (VoxCracks): each voxel the frame it cracks on, 255 never, (x * length + y) * length + z
//  - a hit sends out a few walks over the vox's surface from where it landed, wrapping round its edges and corners,
//      branching; a walk's voxels crack later the further along they are (zox_vox_crack_grow a frame): it grows
//  - the cracks hold every frame at once: a frame is the vox's own voxels (its CloneVoxLink's), cracked where theirs is
//      at or before it, its colours darker each frame (black on its last), some cracked voxels gone (its crumble)
//  - past its last frame it pops: more of it gone each frame till none is left (zox_vox_crack_pop frames)
#define zox_vox_crack_grow 2            // voxels a walk grows a frame
#define zox_vox_crack_walks_min 2
#define zox_vox_crack_walks_max 4
#define zox_vox_crack_branch_chance 7   // 1 in this a step branches
#define zox_vox_crack_pop 4             // frames past the last it takes to fall apart
#define zox_vox_crack_near 2            // voxels: a hit this close to a crack starts none of its own

static const color_rgb vox_crack_color = { 12, 9, 8 };

static inline uint vox_crack_hash(uint a, uint b, uint c, uint d) {
    uint h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 0x165667B1u) * 0xC2B2AE3Du ^ (d + 0x27D4EB2Fu) * 0x2545F491u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

// 0 to 1
static inline float vox_crack_random(uint a, uint b, uint c, uint d) {
    return (vox_crack_hash(a, b, c, d) & 0xffff) / 65535.0f;
}

static inline int vox_crack_index(int length, int x, int y, int z) {
    return (x * length + y) * length + z;
}

// marks a voxel cracking on frame, the earliest kept
static inline void vox_crack_mark(byte* cracks, int length, const float* p, int frame) {
    const int x = int_clamp((int) floorf(p[0]), 0, length - 1);
    const int y = int_clamp((int) floorf(p[1]), 0, length - 1);
    const int z = int_clamp((int) floorf(p[2]), 0, length - 1);
    byte* at = &cracks[vox_crack_index(length, x, y, z)];
    const byte value = (byte) int_min(frame, 254);
    if (value < *at) {
        *at = value;
    }
}

// a walk over the surface: on the face whose normal is axis n (sign sn), heading dir (none along n); over an edge it
//  carries on down the next face (what's past the edge turns into the way down)
static void vox_crack_walk(byte* cracks, int length, float* p, float* dir, byte n, float sn, int steps, int frame,
    uint seed, uint walk, byte depth)
{
    const float lo = 0.5f, hi = length - 0.5f;
    for (int s = 0; s < steps; s++) {
        // turn a little within its face
        const byte u = (n + 1) % 3, v = (n + 2) % 3;
        const float turn = (vox_crack_random(seed, walk, s, 1) - 0.5f) * 0.9f;
        const float du = dir[u] * cosf(turn) - dir[v] * sinf(turn);
        const float dv = dir[u] * sinf(turn) + dir[v] * cosf(turn);
        dir[u] = du;
        dir[v] = dv;
        dir[n] = 0;
        for (byte a = 0; a < 3; a++) {
            p[a] += dir[a];
        }
        // over an edge: onto the face it went past
        for (byte a = 0; a < 3; a++) {
            if (a == n || (p[a] <= hi && p[a] >= lo)) {
                continue;
            }
            const float side = p[a] > hi ? 1 : -1;
            const float over = side > 0 ? p[a] - hi : lo - p[a];
            p[a] = side > 0 ? hi : lo;
            p[n] -= sn * over;
            dir[n] = -sn * fabsf(dir[a]);
            dir[a] = 0;
            n = a;
            sn = side;
            break;
        }
        vox_crack_mark(cracks, length, p, frame + s / zox_vox_crack_grow);
        if (depth < 2 && s > 0 && vox_crack_hash(seed, walk, s, 2) % zox_vox_crack_branch_chance == 0) {
            float p2[3] = { p[0], p[1], p[2] };
            const byte u2 = (n + 1) % 3, v2 = (n + 2) % 3;
            const float side_turn = (vox_crack_random(seed, walk, s, 3) > 0.5f ? 1 : -1) *
                (0.6f + 0.5f * vox_crack_random(seed, walk, s, 4));
            float d2[3] = { 0, 0, 0 };
            d2[u2] = dir[u2] * cosf(side_turn) - dir[v2] * sinf(side_turn);
            d2[v2] = dir[u2] * sinf(side_turn) + dir[v2] * cosf(side_turn);
            vox_crack_walk(cracks, length, p2, d2, n, sn, (steps - s) / 2, frame + s / zox_vox_crack_grow, seed,
                walk * 31 + s + 7, depth + 1);
        }
    }
}

// is a crack already within zox_vox_crack_near of a voxel (a hit there starts no crack of its own)
static inline byte vox_crack_near(const byte* cracks, int length, int3 at) {
    for (int x = at.x - zox_vox_crack_near; x <= at.x + zox_vox_crack_near; x++)
    for (int y = at.y - zox_vox_crack_near; y <= at.y + zox_vox_crack_near; y++)
    for (int z = at.z - zox_vox_crack_near; z <= at.z + zox_vox_crack_near; z++) {
        if (x >= 0 && y >= 0 && z >= 0 && x < length && y < length && z < length &&
            cracks[vox_crack_index(length, x, y, z)] != 255) {
            return 1;
        }
    }
    return 0;
}

// a hit: local its place in the vox (0 to 1 each axis), normal the face it hit (none: its top's middle), its cracks
//  from frame on, until frames (each walk long enough to reach its last); 0 if a crack's already near it
byte vox_crack_add(byte* cracks, int length, float3 local, float3 normal, byte frame, byte frames, uint seed) {
    const float ax = fabsf(normal.x), ay = fabsf(normal.y), az = fabsf(normal.z);
    byte n;
    float sn;
    if (ax >= ay && ax >= az && ax > 0) {
        n = 0;
        sn = normal.x < 0 ? -1 : 1;
    } else if (ay >= az && ay > 0) {
        n = 1;
        sn = normal.y < 0 ? -1 : 1;
    } else if (az > 0) {
        n = 2;
        sn = normal.z < 0 ? -1 : 1;
    } else {
        n = 1;
        sn = 1;
        local = (float3) { 0.5f, 1, 0.5f };
    }
    float p[3] = { clampf(local.x, 0, 1) * length, clampf(local.y, 0, 1) * length, clampf(local.z, 0, 1) * length };
    for (byte a = 0; a < 3; a++) {
        p[a] = clampf(p[a], 0.5f, length - 0.5f);
    }
    p[n] = sn > 0 ? length - 0.5f : 0.5f;
    const int3 at = { (int) p[0], (int) p[1], (int) p[2] };
    if (vox_crack_near(cracks, length, at)) {
        return 0;
    }
    const uint hit_seed = vox_crack_hash(seed, at.x, at.y, at.z);
    vox_crack_mark(cracks, length, p, frame);
    const int steps = (frames > frame ? frames - frame : 1) * zox_vox_crack_grow;
    const int walks = zox_vox_crack_walks_min + vox_crack_hash(hit_seed, 0, 0, 0) % (zox_vox_crack_walks_max -
        zox_vox_crack_walks_min + 1);
    const float start = vox_crack_random(hit_seed, 0, 0, 5) * 2.0f * (float) M_PI;
    const byte u = (n + 1) % 3, v = (n + 2) % 3;
    for (int w = 0; w < walks; w++) {
        const float angle = start + w * 2.0f * (float) M_PI / walks + (vox_crack_random(hit_seed, w, 0, 6) - 0.5f) * 0.8f;
        float wp[3] = { p[0], p[1], p[2] };
        float dir[3] = { 0, 0, 0 };
        dir[u] = cosf(angle);
        dir[v] = sinf(angle);
        vox_crack_walk(cracks, length, wp, dir, n, sn, steps, frame, hit_seed, w + 1, 0);
    }
    return 1;
}

// a voxel at a frame (frames: its count before it pops): its own value, the crack colour (crack_value) or gone
static inline byte vox_crack_voxel(byte value, byte crack, int index, byte frame, byte frames, byte crumble,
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
    if (crack > frame) {
        return value;
    }
    return roll < crumble / 255.0f ? 0 : crack_value;
}

// its colours at a frame: its own, darker each frame, black from its last; the crack colour after them
static inline void vox_crack_colors(color_rgb* colors, const color_rgb* source, int count, byte frame, byte frames) {
    const float dark = frames > 1 ? 1 - int_min(frame, frames - 1) / (float) (frames - 1) : 1;
    for (int i = 0; i < count; i++) {
        colors[i] = (color_rgb) { (byte) (source[i].r * dark), (byte) (source[i].g * dark), (byte) (source[i].b * dark) };
    }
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
    vox_crack_colors(colors->value, source_colors->value, count, frame, frames);
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++)
    for (int z = 0; z < length; z++) {
        const byte3 at = { x, y, z };
        const int index = vox_crack_index(length, x, y, z);
        const byte value = vox_crack_voxel(getv_VoxelNode(source, depth, at), cracks[index], index, frame, frames,
            crumble, (byte) (count + 1), seed);
        set_VoxelNode(voxels, depth, at, value);
    }
    optimize_reduce_VoxelNode(voxels);
}
