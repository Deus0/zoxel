// tst: coop_block_crack, split screen: a block each player hits shows its cracks (a crack vox of its model drawn in
//  its place, vodes3 block_health.c) on their screen
//  - both look down at the ground, each hits the block its ray is on (0.8 of its least health, it doesn't break)
//  - a crack vox spawns at each block; screenshots tst/coop_block_crack.ppm (both halves)
//  - play test 2026-11-20: the second player saw no crack
//  - each block's top face on its player's half shows cracks: pixels near black against a screenshot before the hit
//      (once its frame reaches its damage's and it's meshed); the old overlay cube was drawn see through, its color
//      never set (uniform location 0 taken for none, basic3_render_system), it was invisible
//  - run: bash bsh/tst.sh coop_block_crack [--gpu_meshing]
extern char zox_screenshot_request[256];
int zox_tst_crack_stage = 0;
int zox_tst_crack_frames = 0;
int zox_tst_crack_cubes = 0;
byte zox_tst_crack_shot = 0;
// each crack vox's top face's middle, and each player's camera as the screenshot was taken
float3 zox_tst_crack_tops[8];
float zox_tst_crack_halves[8];      // each crack vox's half size
int zox_tst_crack_tops_count = 0;
float4x4 zox_tst_crack_views[2];

static inline entity zox_tst_crack_camera(ecs* world, int p) {
    const entity character = zox_get_link(world, zox_players[p], CharacterLink);
    const entity skeleton = zox_get_link(world, character, SkeletonLink);
    const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    return zox_valid(head) ? zox_get_child_by_id(world, head, zox_id(Camera)) : 0;
}

// a crack's frame shown and the one it heads for: a crack vox's or textured cracks' (the Vox Cracks setting off)
static inline byte zox_tst_crack_arrived(ecs* world, entity e) {
    if (zox_has(e, CrackTexture)) {
        return zox_getv(e, TextureFrame) == zox_getv(e, TextureFrameTarget) && zox_get(e, TextureData)->length;
    }
    return zox_getv(e, ModelFrame) == zox_getv(e, ModelFrameTarget) && !zox_has(e, VoxCracksDirty) &&
        !zox_has(e, VoxelNodeDirty);
}

// its half size: a crack vox's voxels, a textured crack cube's scale
static inline float zox_tst_crack_half(ecs* world, entity e) {
    return zox_has(e, CrackTexture) ? zox_getv(e, Scale1) * default_cube_size :
        octree_size(zox_getv(e, NodeDepth)) * zox_getv(e, BlockScale) * 0.5f;
}

static inline int zox_tst_crack_count(ecs* world) {
    int count = 0;
    ecs_iter_t it = ecs_each_id(world, zox_id(VoxCracks));
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_is_prefab(e)) {
                continue;
            }
            count++;
            const float3 p = zox_getv(e, Position3D);
            if (zox_tst_crack_tops_count < 8) {
                // its top: half its size up
                const float half = zox_tst_crack_half(world, e);
                zox_tst_crack_halves[zox_tst_crack_tops_count] = half;
                zox_tst_crack_tops[zox_tst_crack_tops_count++] = (float3) { p.x, p.y + half, p.z };
            }
            zox_log("[tst] crack at [%.2f %.2f %.2f] textured [%i]", p.x, p.y, p.z, zox_has(e, CrackTexture));
        }
    }
    return count;
}

byte zox_tst_coop_block_crack_ready(ecs* world) {
    if (!zox_tst_coop_playing(world)) {
        return 0;
    }
    zox_tst_crack_frames++;
    zox_tst_progress(zox_tst_crack_stage * 1000 + zox_tst_crack_frames);
    for (int p = 0; p < 2; p++) {
        const entity camera = zox_tst_crack_camera(world, p);
        if (zox_valid(camera)) {
            // looking down at the ground, the sign that looks down (as tst guard_pitch)
            float3 euler = quaternion_to_euler(zox_getv(camera, LocalRotation3D));
            const float3 ahead = float4_rotate_float3(euler_to_quaternion((float3) { 0.5f, euler.y, euler.z }), (float3) { 0, 0, -1 });
            euler.x = ahead.y < 0 ? 1.0f : -1.0f;
            zox_setv(camera, LocalRotation3D, euler_to_quaternion(euler));
        }
    }
    if (zox_tst_crack_stage == 0) {
        zox_tst_waiting = "both looking down, their rays on the ground";
        // the ground before it's hit, to see each crack darken it
        if (zox_tst_crack_frames == 50) {
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("coop_block_crack_before.ppm"));
        }
        if (zox_tst_crack_frames < 60) {
            return 0;
        }
        int hit = 0;
        for (int p = 0; p < 2; p++) {
            const entity character = zox_get_link(world, zox_players[p], CharacterLink);
            const RaycastVoxelData* ray = zox_has(character, RaycastVoxelData) ? zox_get(character, RaycastVoxelData) : NULL;
            if (ray && ray->result == rayhit_terrain && zox_valid(ray->chunk)) {
                // as damage_terrain_block (skills, after huds) queues it
                zox_muter(ray->chunk, BlockDamageQueue, queue);
                const float least = zox_valid(ray->hit_block) && zox_has(ray->hit_block, BlockHealth) ? zox_getv(ray->hit_block, BlockHealth).x : 1;
                a_BlockDamageQueue(queue, (BlockDamageUpdate) { .position = ray->positionl, .damage = 0.8f * least, .hit = ray->hit,
                    .normal = ray->normal });
                hit++;
            }
            zox_log("[tst] player [%i]'s ray [%i]", p + 1, ray ? ray->result : -1);
        }
        if (hit < 2) {
            return zox_tst_crack_frames > 600;
        }
        zox_tst_crack_stage = 1;
        zox_tst_crack_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the cracks at their frames, a screenshot";
    if (zox_tst_crack_frames < 20) {
        return 0;
    }
    if (!zox_tst_crack_shot) {
        // each crack shown at the frame its damage picks (grown a frame at a time)
        int cracks = 0, arrived = 0;
        ecs_iter_t it = ecs_each_id(world, zox_id(VoxCracks));
        while (ecs_each_next(&it)) {
            for (int i = 0; i < it.count; i++) {
                const entity e = it.entities[i];
                if (zox_is_prefab(e)) {
                    continue;
                }
                cracks++;
                arrived += zox_tst_crack_arrived(world, e);
            }
        }
        if ((cracks < 2 || arrived < cracks) && zox_tst_crack_frames < 300) {
            return 0;
        }
        zox_tst_crack_cubes = zox_tst_crack_count(world);
        for (int p = 0; p < 2; p++) {
            const entity camera = zox_tst_crack_camera(world, p);
            zox_tst_crack_views[p] = zox_valid(camera) ? zox_getv(camera, ViewProjectionMatrix) : float4x4_identity;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("coop_block_crack.ppm"));
        zox_tst_crack_shot = 1;
        zox_tst_crack_frames = 0;
        return 0;
    }
    return zox_tst_crack_frames > 10;
}

// pixels in a box (x0 to x1, y0 to y1) that turned near black (a crack voxel) against before, the damage popup's red
//  text skipped; compared the pixels compared
static inline int zox_tst_crack_darkened(const byte* before, const byte* after, int2 size, int4 box, int* compared) {
    int cracked = 0;
    *compared = 0;
    for (int py = int_max(box.z, 0); py <= int_min(box.w, size.y - 1); py++) {
        for (int px = int_max(box.x, 0); px <= int_min(box.y, size.x - 1); px++) {
            const byte* a = zox_tst_ppm_pixel(before, size, px, py);
            const byte* b = zox_tst_ppm_pixel(after, size, px, py);
            if (b[0] > 120 && b[0] > 2 * (b[1] + b[2])) {
                continue;   // the popup's red
            }
            const int was = a[0] + a[1] + a[2], now = b[0] + b[1] + b[2];
            cracked += now * 3 < was;
            (*compared)++;
        }
    }
    return cracked;
}

void zox_tst_coop_block_crack_check(ecs* world) {
    (void) world;
    zox_log("[tst] coop_block_crack: [%i] crack voxes", zox_tst_crack_cubes);
    zox_tst_check(zox_tst_crack_stage == 1, "the players' rays never both hit the ground");
    zox_tst_check(zox_tst_crack_cubes >= 2, "[%i] crack voxes for two blocks hit", zox_tst_crack_cubes);
    int2 size, size_before;
    byte* after = zox_tst_load_ppm(zox_tst_path("coop_block_crack.ppm"), &size);
    byte* before = zox_tst_load_ppm(zox_tst_path("coop_block_crack_before.ppm"), &size_before);
    zox_tst_check(after && before && size.x == size_before.x && size.y == size_before.y, "no screenshots to compare");
    if (after && before && size.x == size_before.x && size.y == size_before.y) {
        // side by side halves, player 1 on the left
        const int half = size.x / 2;
        for (int p = 0; p < 2; p++) {
            int best = -1;
            int best_of = 0;
            for (int c = 0; c < zox_tst_crack_tops_count; c++) {
                // its top face's corners on its player's half: the box round them
                const float3 t = zox_tst_crack_tops[c];
                const float h = zox_tst_crack_halves[c];
                int4 box = { 1 << 30, -(1 << 30), 1 << 30, -(1 << 30) };
                byte seen = 1;
                for (int k = 0; k < 4; k++) {
                    const float3 corner = { t.x + (k & 1 ? h : -h), t.y, t.z + (k & 2 ? h : -h) };
                    const float4 point = camera_project_point(zox_tst_crack_views[p], corner);
                    if (point.w <= 0 || point.x < -1 || point.x > 1 || point.y < -1 || point.y > 1) {
                        seen = 0;
                        break;
                    }
                    const int x = p * half + (int) ((0.5f + 0.5f * point.x) * half);
                    const int y = (int) ((0.5f - 0.5f * point.y) * size.y);
                    box = (int4) { int_min(box.x, x), int_max(box.y, x), int_min(box.z, y), int_max(box.w, y) };
                }
                if (!seen) {
                    continue;
                }
                // a little in from its edges (the terrain's outline round each block)
                box = (int4) { box.x + 3, box.y - 3, box.z + 3, box.w - 3 };
                const int x = (box.x + box.y) / 2, y = (box.z + box.w) / 2;
                int compared = 0;
                const int cracked = zox_tst_crack_darkened(before, after, size, box, &compared);
                zox_log("[tst] player [%i]'s view: crack [%i] at [%ix%i], [%i] of [%i] pixels cracked dark", p + 1, c, x,
                    y, cracked, compared);
                if (cracked > best) {
                    best = cracked;
                    best_of = compared;
                }
            }
            zox_tst_check(best_of >= 100 && best >= 4, "player [%i] sees no crack on its block ([%i] pixels cracked dark)",
                p + 1, best);
        }
    }
    free(after);
    free(before);
}
