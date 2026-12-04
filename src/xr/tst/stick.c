// tst: xr_stick, stick locomotion through the real controller, character physics and XR body systems
//  - a full character on bare floor and wall collision chunks, no game, streaming or rendering; the first phase waits
//    for its complete two-legged skeleton, eyes and view scale to settle, not a fixed spawn delay
//  - 72 and 90 fps: the view walks at its top speed three frames after input, steadily, and stops three after release
//  - turning while walking keeps that speed; turning still doesn't swing the eyes sideways
//  - the body walks by physics and recentres after release; at the wall it stays behind while the led eyes and near
//    plane stay out of the wall, with the lead capped
//  - the body and its head camera are checked every frame: a dead body or detached view fails instead of measuring air
//  - run: bash bsh/tst.sh xr_stick
#define zox_tst_xs_phases 5
#define zox_tst_xs_input_start 30
#define zox_tst_xs_walk_frames 30
#define zox_tst_xs_phase_cap 150
#define zox_tst_xs_depth 4
#define zox_tst_xs_scale 0.5f
const char* zox_tst_xs_names[zox_tst_xs_phases] = { "72fps", "90fps", "turning", "turning still", "wall" };
const double zox_tst_xs_dts[zox_tst_xs_phases] = { 1.0 / 72.0, 1.0 / 90.0, 1.0 / 72.0, 1.0 / 72.0, 1.0 / 72.0 };
int zox_tst_xs_fixture_stage = 0;
entity zox_tst_xs_terrain = 0;
entity zox_tst_xs_floor = 0;
entity zox_tst_xs_walls = 0;
entity zox_tst_xs_realm = 0;
int zox_tst_xs_fixture_frames = 0;
int zox_tst_xs_fixture_stable = 0;
float3 zox_tst_xs_fixture_eyes;
float zox_tst_xs_fixture_scale = -1;
float3 zox_tst_xs_rest = { 0, 3, 0 };
const float zox_tst_xs_yaw = 0.45f;
int zox_tst_xs_phase = 0;
int zox_tst_xs_frame = 0;
int zox_tst_xs_walk_end = 0;
int zox_tst_xs_settled = 0;
float3 zox_tst_xs_eyes_last;
float zox_tst_xs_min[zox_tst_xs_phases], zox_tst_xs_max[zox_tst_xs_phases], zox_tst_xs_stopped[zox_tst_xs_phases];
float zox_tst_xs_lead_after[zox_tst_xs_phases];
byte zox_tst_xs_recentered[zox_tst_xs_phases];
float zox_tst_xs_top = 0;
float3 zox_tst_xs_from, zox_tst_xs_dir;
float zox_tst_xs_face = -1;
float zox_tst_xs_eyes_most = -1;
float zox_tst_xs_body_moved = -1;
float zox_tst_xs_lead_most = 0;
int zox_tst_xs_eyes_in = 0;
byte zox_tst_xs_wall_built = 0;
byte zox_tst_xs_wall_contact = 0;

void zox_tst_xr_stick_setup() {
    zox_tst_xr_sim_setup();
}

static inline byte zox_tst_xs_floor_solid(const int3 block) {
    return block.y >= 0 && block.y < 4;
}

static inline byte zox_tst_xs_solid(const int3 block) {
    if (zox_tst_xs_floor_solid(block)) {
        return 1;
    }
    if (block.y < 4 || block.y >= 12) {
        return 0;
    }
    const float3 dir = { sinf(zox_tst_xs_yaw), 0, cosf(zox_tst_xs_yaw) };
    const float3 side = float3_cross(float3_up, dir);
    for (float ahead = 1.0f; ahead <= 1.75f; ahead += 0.25f) {
        for (float across = -1; across <= 1; across += 0.25f) {
            const float3 p = float3_add(float3_scale(dir, ahead), float3_scale(side, across));
            const int3 at = real_position_to_block_position(p, zox_tst_xs_scale);
            if (at.x == block.x && at.z == block.z) {
                return 1;
            }
        }
    }
    return 0;
}

static inline float zox_tst_xs_wall_face(ecs* world, entity character, float eye_height) {
    const float scale = zox_getv(zox_tst_xs_terrain, BlockScale);
    for (float d = 0.3f; d < 2.0f; d += 0.01f) {
        float3 p = float3_add(zox_tst_xs_from, float3_scale(zox_tst_xs_dir, d));
        p.y = eye_height;
        if (terrain_voxel_at(world, zox_tst_xs_terrain, real_position_to_block_position(p, scale)) > 0) {
            return d;
        }
    }
    return -1;
}

static inline void zox_tst_xs_reset_body(ecs* world, entity character) {
    zox_setv(character, Position3D, zox_tst_xs_rest);
    zox_setv(character, LastPosition3D, zox_tst_xs_rest);
    zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, zox_tst_xs_yaw));
    zox_setv(character, Velocity3D, float3_zero);
    zox_setv(character, Acceleration3D, float3_zero);
    zox_setv(character, Omega3D, float3_zero);
    zox_setv(character, Alpha3D, float3_zero);
    zox_setv(character, MoveDirection, float3_zero);
    zox_setv(character, Grounded, 1);
    xr_body_room_started = 0;
    xr_body_view_off = float3_zero;
    xr_body_room_turn = quaternion_identity;
    xr_stick_started = 0;
    xr_stick_lead = float3_zero;
    xr_stick_velocity = float3_zero;
    xr_stick_turn = 0;
    xr_stick_frame_velocity = float3_zero;
    xr_stick_frame_dt = 0;
}

typedef byte (*zox_tst_xs_solid_fun)(const int3 block);

static inline entity zox_tst_xs_spawn_chunk(ecs* world, int3_hashmap* chunks, const int3 position,
    zox_tst_xs_solid_fun is_solid)
{
    const entity chunk = zox_new();
    zox_set(chunk, NodeDepth, { zox_tst_xs_depth });
    zox_add(chunk, VoxelNode);
    zox_muter(chunk, VoxelNode, node);
    create_VoxelNode(node);
    const int length = 1 << zox_tst_xs_depth;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const int3 block = { position.x * length + x, position.y * length + y, position.z * length + z };
        if (is_solid(block)) {
            set_VoxelNode(node, zox_tst_xs_depth, (byte3) { x, y, z }, 1);
        }
    }
    reduce_VoxelNode(node);
    zox_add(chunk, ChunkEntities);
    zox_add(chunk, RenderDisabled);
    zox_add(chunk, RenderDistance);
    int3_hashmap_add(chunks, position, chunk);
    return chunk;
}

static inline entity zox_tst_xs_spawn_terrain(ecs* world, const int3 chunks[4], zox_tst_xs_solid_fun is_solid) {
    const entity block = zox_new();
    zox_set(block, BlockCollider, { zox_block_solid });
    zox_set(block, BlockSound, { 0 });
    const entity realm = zox_new();
    zox_add(realm, BlockLinks);
    zox_muter(realm, BlockLinks, blocks);
    add_to_BlockLinks(blocks, block);
    const entity terrain = zox_new();
    zox_set(terrain, BlockScale, { zox_tst_xs_scale });
    zox_set(terrain, NodeDepth, { zox_tst_xs_depth });
    ChunkLinks chunk_links = { .value = create_int3_hashmap(64) };
    zox_set_ptr(terrain, ChunkLinks, chunk_links);
    zox_link(world, terrain, RealmLink, realm);
    for (int i = 0; i < 4; i++) {
        zox_tst_xs_spawn_chunk(world, chunk_links.value, chunks[i], is_solid);
    }
    return terrain;
}

static inline byte zox_tst_xs_fixture_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage == 0) {
        zox_tst_waiting = "the app and XR player";
        if (!zox_valid(local_game) || !zox_valid(main_app) || !zox_valid(dbg_player) || !zox_valid(xr_camera) ||
            ++zox_tst_xs_fixture_frames < 5)
        {
            return 0;
        }
        zox_tst_xs_realm = spawn_realm(world, local_game, 666);
        zox_setv(zox_tst_xs_realm, GenerateRealm, zox_generate_realm_start);
        zox_set_link(world, local_game, RealmLink, zox_tst_xs_realm);
        zox_tst_xs_fixture_stage = 1;
        return 0;
    }
    if (zox_tst_xs_fixture_stage == 1) {
        zox_tst_waiting = "the XR body's realm";
        if (zox_getv(zox_tst_xs_realm, GenerateRealm)) {
            return 0;
        }
        const int3 chunks[] = { { -1, 0, -1 }, { 0, 0, -1 }, { -1, 0, 0 }, { 0, 0, 0 } };
        zox_tst_xs_floor = zox_tst_xs_spawn_terrain(world, chunks, zox_tst_xs_floor_solid);
        zox_tst_xs_walls = zox_tst_xs_spawn_terrain(world, chunks, zox_tst_xs_solid);
        zox_tst_xs_terrain = zox_tst_xs_floor;
        const entity character = spawn_character3_player(world, prefab_character3_player, dbg_player, zox_tst_xs_realm,
            zox_tst_xs_terrain, zox_getv(zox_tst_xs_realm, Seed), zox_tst_xs_rest,
            quaternion_from_axis_angle(float3_up, zox_tst_xs_yaw), "xr_stick_player");
        zox_remove(character, DisableMovement);
        zox_remove(xr_camera, Roaming);
        attach_camera_to_character(world, xr_camera, character);
        zox_setv(dbg_player, PlayerState, zox_player_state_playing);
        zox_setv(dbg_player, DeviceMode, zox_device_mode_gamepad);
        zox_setv(dbg_player, DeviceModeDirty, zox_dirty_active);
        for (byte i = 0; i < 2; i++) {
            zox_remove(xr_controllers[i], Disabled);
        }
        zox_tst_xs_wall_built = 1;
        zox_tst_xs_fixture_stage = 2;
        return 0;
    }
    const entity character = xr_body_character(world);
    zox_tst_waiting = "the complete XR body to settle on the manual floor";
    float3 feet[2];
    if (!zox_valid(character) || !xr_body_head(world, xr_camera) ||
        !zox_tst_xr_body_feet_get(world, character, feet) || zox_getv(character, Grounded) != 1 ||
        fabsf(zox_getv(character, Velocity3D).y) > 0.05f)
    {
        zox_tst_xs_fixture_stable = 0;
        return 0;
    }
    const float3 eyes = zox_tst_xr_body_eyes();
    const byte still = zox_tst_xs_fixture_scale >= 0 &&
        float3_distance(eyes, zox_tst_xs_fixture_eyes) < 0.0001f &&
        fabsf(xr_view_scale - zox_tst_xs_fixture_scale) < 0.00001f &&
        float3_length(xr_stick_lead) < 0.001f;
    zox_tst_xs_fixture_stable = still ? zox_tst_xs_fixture_stable + 1 : 0;
    zox_tst_xs_fixture_eyes = eyes;
    zox_tst_xs_fixture_scale = xr_view_scale;
    zox_tst_progress(zox_tst_xs_fixture_stable);
    if (zox_tst_xs_fixture_stable < 10) {
        return 0;
    }
    zox_tst_xs_rest = zox_getv(character, Position3D);
    rendering = 0;
    zox_tst_xs_fixture_stage = 3;
    return 1;
}

static inline void zox_tst_xs_next_phase() {
    zox_tst_xs_phase++;
    zox_tst_xs_frame = 0;
    zox_tst_xs_settled = 0;
    xr_sim_script_left_stick = float2_zero;
    xr_sim_script_stick = float2_zero;
}

byte zox_tst_xr_stick_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    if (zox_tst_xs_phase == zox_tst_xs_phases) {
        zox_delta_time_override_count = 0;
        zox_delta_time_override = 0;
        xr_sim_script_left_stick = float2_zero;
        xr_sim_script_stick = float2_zero;
        return 1;
    }
    const entity character = xr_body_character(world);
    const int p = zox_tst_xs_phase;
    if (!zox_alive(character) || !xr_body_head(world, xr_camera) ||
        zox_get_link(world, zox_players[0], CharacterLink) != character)
    {
        zox_tst_check(0, "the physics body or its head camera detached in [%s]", zox_tst_xs_names[p]);
        return 1;
    }
    const int f = zox_tst_xs_frame++;
    const float dt = (float) zox_tst_xs_dts[p];
    const byte wall = p == 4;
    const byte still = p == 3;
    zox_delta_time_override = dt;
    zox_delta_time_override_count = 2;
    zox_tst_waiting = zox_tst_xs_names[p];
    zox_tst_progress(p * 1000 + f);
    if (f == 0) {
        zox_tst_xs_terrain = wall ? zox_tst_xs_walls : zox_tst_xs_floor;
        zox_set_link(world, character, TerrainLink, zox_tst_xs_terrain);
        zox_tst_xs_reset_body(world, character);
        zox_tst_xs_min[p] = 1000;
        zox_tst_xs_max[p] = 0;
        zox_tst_xs_stopped[p] = 1000;
        zox_tst_xs_lead_after[p] = 1;
        zox_tst_xs_recentered[p] = 0;
        zox_tst_xs_top = character3_top_speed(world, character).y;
        zox_tst_xs_walk_end = wall ? zox_tst_xs_phase_cap : zox_tst_xs_input_start + zox_tst_xs_walk_frames;
        zox_tst_xs_wall_contact = 0;
        zox_tst_xs_eyes_last = zox_tst_xr_body_eyes();
        if (wall) {
            zox_tst_xs_from = zox_tst_xs_rest;
            zox_tst_xs_dir = float3_normalize(float4_rotate_float3(xr_body_rotation(world, character), (float3) { 0, 0, -1 }));
            zox_tst_xs_dir.y = 0;
            zox_tst_xs_dir = float3_normalize(zox_tst_xs_dir);
            zox_tst_xs_face = -1;
            zox_tst_xs_eyes_most = -1;
            zox_tst_xs_body_moved = -1;
            zox_tst_xs_lead_most = 0;
            zox_tst_xs_eyes_in = 0;
        }
        return 0;
    }
    const float3 eyes = zox_tst_xr_body_eyes();
    const float3 moved = float3_sub(eyes, zox_tst_xs_eyes_last);
    const float speed = sqrtf(moved.x * moved.x + moved.z * moved.z) / dt;
    zox_tst_xs_eyes_last = eyes;
    const float3 velocity = zox_getv(character, Velocity3D);
    const float body_speed = sqrtf(velocity.x * velocity.x + velocity.z * velocity.z);
    if (wall) {
        const float body_along = float3_dot(float3_sub(zox_getv(character, Position3D), zox_tst_xs_from), zox_tst_xs_dir);
        zox_tst_xs_body_moved = float_max(zox_tst_xs_body_moved, body_along);
        const float eye_along = float3_dot(float3_sub(eyes, zox_tst_xs_from), zox_tst_xs_dir);
        zox_tst_xs_eyes_most = float_max(zox_tst_xs_eyes_most, eye_along);
        const float scale = zox_getv(zox_tst_xs_terrain, BlockScale);
        const float3 ahead = float3_add(eyes, float3_scale(zox_tst_xs_dir, 0.05f));
        zox_tst_xs_eyes_in += terrain_voxel_at(world, zox_tst_xs_terrain, real_position_to_block_position(eyes, scale)) > 0 ||
            terrain_voxel_at(world, zox_tst_xs_terrain, real_position_to_block_position(ahead, scale)) > 0;
        zox_tst_xs_lead_most = float_max(zox_tst_xs_lead_most, float3_length(xr_stick_lead));
        if (f == 2) {
            zox_tst_xs_face = zox_tst_xs_wall_face(world, character, eyes.y);
        }
        if (!zox_tst_xs_wall_contact && f > 20 && body_along > 0.4f && body_speed < 0.03f) {
            zox_tst_xs_wall_contact = 1;
            zox_tst_xs_walk_end = f;
        }
    }
    byte walking = !still && f >= zox_tst_xs_input_start && f < zox_tst_xs_walk_end;
    if (wall && zox_tst_xs_wall_contact) {
        walking = 0;
    }
    xr_sim_script_left_stick = walking ? (float2) { 0, 1 } : float2_zero;
    xr_sim_script_stick = (p == 2 && f >= 15 && f < 27) || (still && f >= zox_tst_xs_input_start && f < zox_tst_xs_walk_end) ?
        (float2) { 1, 0 } : float2_zero;
    if (!wall && f >= zox_tst_xs_input_start + 3 && f < zox_tst_xs_walk_end) {
        zox_tst_xs_min[p] = float_min(zox_tst_xs_min[p], speed);
        zox_tst_xs_max[p] = float_max(zox_tst_xs_max[p], speed);
    }
    if (!wall && f == zox_tst_xs_walk_end + 3) {
        zox_tst_xs_stopped[p] = speed;
    }
    const byte released = wall ? zox_tst_xs_walk_end < zox_tst_xs_phase_cap && f > zox_tst_xs_walk_end + 3 :
        f > zox_tst_xs_walk_end + 3;
    const float lead = float3_length(xr_stick_lead);
    zox_tst_xs_settled = released && lead < 0.03f && body_speed < 0.05f ? zox_tst_xs_settled + 1 : 0;
    if (zox_tst_xs_settled >= 3 || f >= zox_tst_xs_walk_end + 150) {
        zox_tst_xs_lead_after[p] = lead;
        zox_tst_xs_recentered[p] = zox_tst_xs_settled >= 3;
        zox_tst_xs_next_phase();
    } else if (wall && f >= zox_tst_xs_phase_cap && zox_tst_xs_walk_end == zox_tst_xs_phase_cap) {
        zox_tst_xs_walk_end = f;
    }
    return 0;
}

void zox_tst_xr_stick_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] xr_stick [turning still]: the eyes moved at most [%.3f] m/s", zox_tst_xs_max[3]);
    zox_tst_check(zox_tst_xs_max[3] < 0.05f, "turning on the spot the eyes moved [%.3f] m/s", zox_tst_xs_max[3]);
    for (int p = 0; p < 4; p++) {
        zox_log("[tst] [metric] xr_stick [%s]: speed [%.3f to %.3f] of [%.3f], stopped [%.3f], lead after [%.3f]",
            zox_tst_xs_names[p], zox_tst_xs_min[p], zox_tst_xs_max[p], zox_tst_xs_top, zox_tst_xs_stopped[p], zox_tst_xs_lead_after[p]);
        if (p < 3) {
            zox_tst_check(zox_tst_xs_min[p] > zox_tst_xs_top * 0.97f && zox_tst_xs_max[p] < zox_tst_xs_top * 1.03f,
                "[%s] the view's speed wasn't steady [%.3f to %.3f] of [%.3f]", zox_tst_xs_names[p],
                zox_tst_xs_min[p], zox_tst_xs_max[p], zox_tst_xs_top);
            zox_tst_check(zox_tst_xs_stopped[p] < 0.05f, "[%s] let go the view coasted [%.3f]", zox_tst_xs_names[p], zox_tst_xs_stopped[p]);
        }
        zox_tst_check(zox_tst_xs_recentered[p] && zox_tst_xs_lead_after[p] < 0.03f,
            "[%s] the physics body didn't recentre, lead [%.3f]", zox_tst_xs_names[p], zox_tst_xs_lead_after[p]);
    }
    zox_log("[tst] [metric] xr_stick [wall]: face [%.3f], eyes [%.3f], body [%.3f], lead [%.3f], eyes in [%i], contact [%i]",
        zox_tst_xs_face, zox_tst_xs_eyes_most, zox_tst_xs_body_moved, zox_tst_xs_lead_most, zox_tst_xs_eyes_in, zox_tst_xs_wall_contact);
    zox_tst_check(zox_tst_xs_wall_built && zox_tst_xs_face > 0, "no wall found ahead (built [%i])", zox_tst_xs_wall_built);
    zox_tst_check(zox_tst_xs_wall_contact, "the physics body never settled at the wall");
    zox_tst_check(zox_tst_xs_body_moved > 0.1f && zox_tst_xs_body_moved < 1.0f, "the body went [%.3f] at a wall 1m ahead", zox_tst_xs_body_moved);
    zox_tst_check(zox_tst_xs_eyes_in == 0, "the eyes saw into the wall [%i] frames", zox_tst_xs_eyes_in);
    zox_tst_check(zox_tst_xs_lead_most <= 0.251f, "the view led the body by [%.3f], past its max", zox_tst_xs_lead_most);
}

void zox_tsts_xr_stick(ecs* world) {
    (void) world;
    zox_tst_add("xr_stick", zox_tst_xr_stick_ready, zox_tst_xr_stick_check, 60);
    zox_tst_set_setup("xr_stick", zox_tst_xr_stick_setup, 1);
    zox_tst_add("xr_stick_world", zox_tst_xr_stick_world_ready, zox_tst_xr_stick_world_check, 150);
    zox_tst_set_setup("xr_stick_world", zox_tst_xr_sim_setup, 1);
    zox_tst_set_game("xr_stick_world");
}
