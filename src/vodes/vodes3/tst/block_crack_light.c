// tst: block_crack_light, a cracked block's vox lit as the terrain round it (rendering3 colored3D_faces, FaceLights)
//  - the test level: a glow stone set into the ground beside the block the player looks down at, its light settled
//  - the block hit lightly (its cracks thin lines), its crack vox drawn in its place: its top face's uncracked pixels as
//      bright as the block's were before the hit (it was lit flat by its brightest neighbour: by a lamp it popped)
//  - run: bash bsh/tst.sh block_crack_light
extern char zox_screenshot_request[256];
int zox_tst_bcl_stage = 0;
int zox_tst_bcl_frames = 0;
entity zox_tst_bcl_chunk = 0;
byte3 zox_tst_bcl_position;
float zox_tst_bcl_ratio = 0;
int zox_tst_bcl_compared = 0;
float4x4 zox_tst_bcl_view;
float3 zox_tst_bcl_top;
float zox_tst_bcl_half = 0;

static inline entity zox_tst_bcl_camera(ecs* world) {
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    const entity skeleton = zox_get_link(world, character, SkeletonLink);
    const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    return zox_valid(head) ? zox_get_child_by_id(world, head, zox_id(Camera)) : 0;
}

// the realm's first block giving off light (a glow stone), its voxel value
static inline byte zox_tst_bcl_glow(ecs* world, entity chunk) {
    const entity manager = zox_get_link(world, chunk, BlockManagerLink);
    if (!zox_valid(manager) || !zox_has(manager, BlockLinks)) {
        return 0;
    }
    const BlockLinks* blocks = zox_get(manager, BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        const entity meta = blocks->value[i];
        if (zox_valid(meta) && zox_has(meta, BlockLight) && zox_getv(meta, BlockLight) > 0 &&
            zox_valid(zox_get_link(world, meta, ModelLink))) {
            return (byte) (i + 1);
        }
    }
    return 0;
}

byte zox_tst_block_crack_light_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_bcl_frames++;
    zox_tst_progress(zox_tst_bcl_stage * 10000 + zox_tst_bcl_frames);
    const entity camera = zox_tst_bcl_camera(world);
    if (zox_valid(camera)) {
        // looking down at the ground (as tst coop_block_crack)
        float3 euler = quaternion_to_euler(zox_getv(camera, LocalRotation3D));
        const float3 ahead = float4_rotate_float3(euler_to_quaternion((float3) { 0.5f, euler.y, euler.z }), (float3) { 0, 0, -1 });
        euler.x = ahead.y < 0 ? 1.0f : -1.0f;
        zox_setv(camera, LocalRotation3D, euler_to_quaternion(euler));
    }
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    const RaycastVoxelData* ray = zox_has(character, RaycastVoxelData) ? zox_get(character, RaycastVoxelData) : NULL;
    if (zox_tst_bcl_stage == 0) {
        zox_tst_waiting = "looking down, a glow stone set beside the block";
        if (zox_tst_bcl_frames < 60 || !ray || ray->result != rayhit_terrain || !zox_valid(ray->chunk)) {
            return zox_tst_bcl_frames > 600;
        }
        const byte glow = zox_tst_bcl_glow(world, ray->chunk);
        zox_tst_check(glow, "the realm has no glow stone with a model");
        if (!glow) {
            return 1;
        }
        zox_tst_bcl_chunk = ray->chunk;
        zox_tst_bcl_position = ray->positionl;
        const int last = octree_size(zox_getv(ray->chunk, NodeDepth)) - 1;
        byte3 beside = ray->positionl;
        beside.x = beside.x < last ? beside.x + 1 : beside.x - 1;
        zox_muter(ray->chunk, VoxelNodeQueue, queue);
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = glow, .position = beside });
        zox_tst_bcl_stage = 1;
        zox_tst_bcl_frames = 0;
        return 0;
    }
    if (zox_tst_bcl_stage == 1) {
        // its light flooded and the chunk meshed with it, then the view before the hit
        zox_tst_waiting = "the glow stone's light, a screenshot";
        if (zox_tst_bcl_frames == 120) {
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("block_crack_light_before.ppm"));
        }
        if (zox_tst_bcl_frames < 130 || zox_screenshot_request[0]) {
            return 0;
        }
        const float least = 1;
        zox_muter(zox_tst_bcl_chunk, BlockDamageQueue, queue);
        a_BlockDamageQueue(queue, (BlockDamageUpdate) { .position = zox_tst_bcl_position, .damage = 0.05f * least,
            .hit = ray ? ray->hit : float3_zero, .normal = ray ? ray->normal : float3_zero });
        zox_tst_bcl_stage = 2;
        zox_tst_bcl_frames = 0;
        return 0;
    }
    if (zox_tst_bcl_stage == 2) {
        // its crack vox drawing the block, the chunk meshed without it
        zox_tst_waiting = "the crack vox drawing the block";
        const VoxelNode* tree = zox_get(zox_tst_bcl_chunk, VoxelNode);
        const VoxelNode* leaf = get_VoxelNode(tree, zox_getv(zox_tst_bcl_chunk, NodeDepth), zox_tst_bcl_position);
        const entity block = leaf && is_linked_VoxelNode(leaf) ? get_entity_VoxelNode(leaf) : 0;
        const entity crack = zox_valid(block) ? block_health_crack(world, block) : 0;
        const byte drawn = zox_valid(crack) && zox_has(block, VoxelDrawn) && zox_getv(crack, MeshRenderCount) &&
            !block_crack_chunk_meshing(world, zox_tst_bcl_chunk);
        if (zox_tst_bcl_half == 0 && !drawn) {
            return zox_tst_bcl_frames > 300;
        }
        if (zox_tst_bcl_half == 0) {
            const float3 p = zox_getv(crack, Position3D);
            zox_tst_bcl_half = octree_size(zox_getv(crack, NodeDepth)) * zox_getv(crack, BlockScale) * 0.5f;
            zox_tst_bcl_top = (float3) { p.x, p.y + zox_tst_bcl_half, p.z };
            zox_tst_bcl_view = zox_getv(camera, ViewProjectionMatrix);
            zox_tst_bcl_frames = 0;
            return 0;
        }
        if (zox_tst_bcl_frames == 10) {
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("block_crack_light.ppm"));
        }
        if (zox_tst_bcl_frames < 12 || zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_bcl_stage = 3;
        return 1;
    }
    return 1;
}

void zox_tst_block_crack_light_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_bcl_stage == 3, "it never got its crack vox drawn and seen (stage [%i])", zox_tst_bcl_stage);
    int2 size, size_before;
    byte* after = zox_tst_load_ppm(zox_tst_path("block_crack_light.ppm"), &size);
    byte* before = zox_tst_load_ppm(zox_tst_path("block_crack_light_before.ppm"), &size_before);
    if (after && before && size.x == size_before.x && size.y == size_before.y && zox_tst_bcl_half > 0) {
        // its top face's box on screen, a little in from its edges
        int4 box = { 1 << 30, -(1 << 30), 1 << 30, -(1 << 30) };
        for (int k = 0; k < 4; k++) {
            const float h = zox_tst_bcl_half;
            const float3 corner = { zox_tst_bcl_top.x + (k & 1 ? h : -h), zox_tst_bcl_top.y, zox_tst_bcl_top.z + (k & 2 ? h : -h) };
            const float4 point = camera_project_point(zox_tst_bcl_view, corner);
            const int x = (int) ((0.5f + 0.5f * point.x) * size.x), y = (int) ((0.5f - 0.5f * point.y) * size.y);
            box = (int4) { int_min(box.x, x), int_max(box.y, x), int_min(box.z, y), int_max(box.w, y) };
        }
        box = (int4) { box.x + 4, box.y - 4, box.z + 4, box.w - 4 };
        long was = 0, now = 0;
        for (int y = int_max(box.z, 0); y <= int_min(box.w, size.y - 1); y++) {
            for (int x = int_max(box.x, 0); x <= int_min(box.y, size.x - 1); x++) {
                const byte* a = zox_tst_ppm_pixel(before, size, x, y);
                const byte* b = zox_tst_ppm_pixel(after, size, x, y);
                const int sa = a[0] + a[1] + a[2], sb = b[0] + b[1] + b[2];
                if (sb * 3 < sa || (b[0] > 120 && b[0] > 2 * (b[1] + b[2]))) {
                    continue;   // a crack, or the damage popup's red
                }
                was += sa;
                now += sb;
                zox_tst_bcl_compared++;
            }
        }
        zox_tst_bcl_ratio = was ? now / (float) was : 0;
    }
    zox_log("[tst] block_crack_light: its top's uncracked pixels [%.3f] as bright as before the hit, [%i] compared",
        zox_tst_bcl_ratio, zox_tst_bcl_compared);
    zox_tst_check(zox_tst_bcl_compared > 200, "[%i] pixels of its top compared", zox_tst_bcl_compared);
    zox_tst_check(zox_tst_bcl_ratio > 0.9f && zox_tst_bcl_ratio < 1.1f,
        "its crack vox [%.3f] as bright as the block was beside a glow stone", zox_tst_bcl_ratio);
    free(after);
    free(before);
}
