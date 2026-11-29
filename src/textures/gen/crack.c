// a cube's cracks as a grid of voxels (VoxCracks): each voxel the frame it cracks on, 255 never,
//  (x * length + y) * length + z; drawn as a vox's own voxels (models fun/crack.c) or on its 6 faces' texture
//  (generate_texture_crack below, the low option), the same cracks either way
//  - a hit sends out a few walks over the vox's surface from where it landed, wrapping round its edges and corners,
//      branching; a walk's voxels crack later the further along they are (zox_vox_crack_grow a frame): it grows
//  - and as it takes more damage, more small cracks open over it (vox_crack_spread, seeded: a few each frame), the
//      hits' the biggest
//  - the cracks hold every frame at once: a voxel shows cracked on a frame at or after its own
//  - its cracks widen a voxel a frame round their lines (vox_crack_widen): from its lines on its first frame to all
//      of it black on its last (it broke), frame by frame
#define zox_vox_crack_grow 3            // voxels a hit's walk grows a frame
#define zox_vox_crack_walks_min 3       // a hit's walks
#define zox_vox_crack_walks_max 5
#define zox_vox_crack_spread 2          // small cracks opening each frame of damage, away from the hits
#define zox_vox_crack_spread_steps 5    // a small crack's walks' length at most, a voxel a frame
#define zox_vox_crack_branch_chance 7   // 1 in this a step branches
#define zox_vox_crack_near 2            // voxels: a hit this close to a crack starts none of its own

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
    int grow, uint seed, uint walk, byte depth)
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
        vox_crack_mark(cracks, length, p, frame + s / grow);
        if (depth < 2 && s > 0 && vox_crack_hash(seed, walk, s, 2) % zox_vox_crack_branch_chance == 0) {
            float p2[3] = { p[0], p[1], p[2] };
            const byte u2 = (n + 1) % 3, v2 = (n + 2) % 3;
            const float side_turn = (vox_crack_random(seed, walk, s, 3) > 0.5f ? 1 : -1) *
                (0.6f + 0.5f * vox_crack_random(seed, walk, s, 4));
            float d2[3] = { 0, 0, 0 };
            d2[u2] = dir[u2] * cosf(side_turn) - dir[v2] * sinf(side_turn);
            d2[v2] = dir[u2] * sinf(side_turn) + dir[v2] * cosf(side_turn);
            vox_crack_walk(cracks, length, p2, d2, n, sn, (steps - s) / 2, frame + s / grow, grow, seed,
                walk * 31 + s + 7, depth + 1);
        }
    }
}

// is a crack showing by frame within zox_vox_crack_near of a voxel (a hit there starts no crack of its own; ones yet
//  to open don't count)
static inline byte vox_crack_near(const byte* cracks, int length, int3 at, byte frame) {
    for (int x = at.x - zox_vox_crack_near; x <= at.x + zox_vox_crack_near; x++)
    for (int y = at.y - zox_vox_crack_near; y <= at.y + zox_vox_crack_near; y++)
    for (int z = at.z - zox_vox_crack_near; z <= at.z + zox_vox_crack_near; z++) {
        if (x >= 0 && y >= 0 && z >= 0 && x < length && y < length && z < length &&
            cracks[vox_crack_index(length, x, y, z)] <= frame) {
            return 1;
        }
    }
    return 0;
}

// a crack from a point on face n (sign sn): walks of steps voxels, growing grow a frame from frame
static void vox_crack_start(byte* cracks, int length, const float* p, byte n, float sn, int frame, int steps, int grow,
    int walks, uint seed)
{
    vox_crack_mark(cracks, length, p, frame);
    const float start = vox_crack_random(seed, 0, 0, 5) * 2.0f * (float) M_PI;
    const byte u = (n + 1) % 3, v = (n + 2) % 3;
    for (int w = 0; w < walks; w++) {
        const float angle = start + w * 2.0f * (float) M_PI / walks + (vox_crack_random(seed, w, 0, 6) - 0.5f) * 0.8f;
        float wp[3] = { p[0], p[1], p[2] };
        float dir[3] = { 0, 0, 0 };
        dir[u] = cosf(angle);
        dir[v] = sinf(angle);
        vox_crack_walk(cracks, length, wp, dir, n, sn, steps, frame, grow, seed, w + 1, 0);
    }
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
    if (vox_crack_near(cracks, length, at, frame)) {
        return 0;
    }
    const uint hit_seed = vox_crack_hash(seed, at.x, at.y, at.z);
    const int steps = (frames > frame ? frames - frame : 1) * zox_vox_crack_grow;
    const int walks = zox_vox_crack_walks_min + vox_crack_hash(hit_seed, 0, 0, 0) % (zox_vox_crack_walks_max -
        zox_vox_crack_walks_min + 1);
    vox_crack_start(cracks, length, p, n, sn, frame, steps, zox_vox_crack_grow, walks, hit_seed);
    return 1;
}

// as it takes damage, small cracks open over it: a few each frame (zox_vox_crack_spread) from its second, at seeded
//  places on any of its faces, each a short walk or two growing a voxel a frame
void vox_crack_spread(byte* cracks, int length, byte frames, uint seed) {
    for (int f = 1; f < frames - 1; f++) {
        for (int k = 0; k < zox_vox_crack_spread; k++) {
            const uint s = vox_crack_hash(seed, f, k, 11);
            const byte n = s % 3;
            const float sn = (s >> 2) & 1 ? 1 : -1;
            float p[3];
            for (byte a = 0; a < 3; a++) {
                p[a] = 0.5f + vox_crack_random(s, a, 0, 12) * (length - 1);
            }
            p[n] = sn > 0 ? length - 0.5f : 0.5f;
            const int steps = int_min((frames - f) + 1, zox_vox_crack_spread_steps);
            vox_crack_start(cracks, length, p, n, sn, f, steps, 1, 1 + (s >> 3) % 2, s);
        }
    }
}

// its cracks widened: each voxel the frame its nearest line reaches it, a voxel a frame (a city block distance, two
//  sweeps), all of it by its last frame
void vox_crack_widen(const byte* lines, byte* widened, int length, byte frames) {
    const int count = length * length * length;
    memcpy(widened, lines, count);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        byte* at = &widened[vox_crack_index(length, x, y, z)];
        if (x && widened[vox_crack_index(length, x - 1, y, z)] + 1 < *at) *at = widened[vox_crack_index(length, x - 1, y, z)] + 1;
        if (y && widened[vox_crack_index(length, x, y - 1, z)] + 1 < *at) *at = widened[vox_crack_index(length, x, y - 1, z)] + 1;
        if (z && widened[vox_crack_index(length, x, y, z - 1)] + 1 < *at) *at = widened[vox_crack_index(length, x, y, z - 1)] + 1;
    }
    for (int x = length - 1; x >= 0; x--) for (int y = length - 1; y >= 0; y--) for (int z = length - 1; z >= 0; z--) {
        byte* at = &widened[vox_crack_index(length, x, y, z)];
        if (x < length - 1 && widened[vox_crack_index(length, x + 1, y, z)] + 1 < *at) *at = widened[vox_crack_index(length, x + 1, y, z)] + 1;
        if (y < length - 1 && widened[vox_crack_index(length, x, y + 1, z)] + 1 < *at) *at = widened[vox_crack_index(length, x, y + 1, z)] + 1;
        if (z < length - 1 && widened[vox_crack_index(length, x, y, z + 1)] + 1 < *at) *at = widened[vox_crack_index(length, x, y, z + 1)] + 1;
    }
    const byte last = frames > 0 ? frames - 1 : 0;
    for (int i = 0; i < count; i++) {
        if (widened[i] > last) {
            widened[i] = last;
        }
    }
}


// textured cracks: its 6 faces side by side in a texture (size.x = 6 * size.y, as cube2_uvs_sides lays them out), a
//  pixel the surface voxel under it, black once its crack (widened) has reached it by frame, clear before
#define zox_crack_sides 6
#define zox_crack_side_size 16      // a face's pixels across: the crack grid's voxels a side
static const color crack_texture_color = { 14, 10, 8, 255 };

// a face's pixel's voxel (direction_* faces, u and v as cube2's uvs lay each face out)
static inline int crack_face_voxel(int length, byte side, int px, int py) {
    const int u = px, v = py, last = length - 1;
    switch (side) {
        case direction_left: return vox_crack_index(length, 0, u, last - v);
        case direction_right: return vox_crack_index(length, last, u, last - v);
        case direction_down: return vox_crack_index(length, v, 0, u);
        case direction_up: return vox_crack_index(length, v, last, u);
        case direction_back: return vox_crack_index(length, u, v, 0);
        default: return vox_crack_index(length, u, v, last);
    }
}

// one frame of its faces' texture from its widened cracks (vox_crack_widen): the grid size.y voxels a side
void generate_texture_crack(color* data, int2 size, const byte* widened, byte frame) {
    const int length = size.y;
    const color clear = { 0, 0, 0, 0 };
    for (byte side = 0; side < zox_crack_sides; side++)
    for (int py = 0; py < length; py++)
    for (int px = 0; px < length; px++) {
        data[py * size.x + side * length + px] = widened[crack_face_voxel(length, side, px, py)] <= frame ?
            crack_texture_color : clear;
    }
}
