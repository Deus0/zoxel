#define zox_net_body_follow 8.0f        // how quickly a body closes on its streamed position, a second
#define zox_net_body_max_speed 24.0f    // its fastest, it moves no quicker than a player could
#define zox_net_body_snap 16.0f         // further than this (a teleport, a respawn) it's put there
#define zox_net_body_turn 12.0f         // how quickly it turns to its streamed rotation

// a character for each peer, in the realm its room or net player is in, once its terrain has loaded
//  - main thread: it spawns characters
void net_body_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_in(NetPosition);
    zox_sys_in(NetRotation);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        zox_sys_i(NetPosition, position);
        zox_sys_i(NetRotation, rotation);
        if (zox_valid(zox_get_link(world, e, NetBodyLink))) {
            continue;
        }
        // its room (host) or net player (client), in a realm while it's in a game
        const entity owner = zox_get_parent(world, e);
        const entity realm = zox_valid(owner) ? zox_get_parent(world, owner) : 0;
        if (!zox_valid(realm) || !zox_has(realm, Realm)) {
            continue;
        }
        const entity terrain = zox_get_link(world, realm, TerrainLink);
        if (!zox_valid(terrain) || zox_has(terrain, Loading)) {
            continue;
        }
        char name[64];
        generate_name((uint) seed->value, name);
        const entity body = spawn_character3(world, prefab_net_body, realm, terrain, seed->value, 0, 0,
            position->value, rotation->value, name);
        zox_link(world, body, NetPeerLink, e);
        zox_link(world, e, NetBodyLink, body);
    }
    zox_sys_on_end();
} zoxd_system(net_body_spawn_system);

// a peer's body follows its streamed transform: steered by its velocity (physics moves it, collides it, and its legs
//  walk by it, walk_state_system), turned towards its rotation
void net_body_follow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_out(Velocity3D);
    zox_sys_out(Rotation3D);
    const float turn = float_min(1, zox_net_body_turn * zox_delta_time);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        zox_sys_o(Rotation3D, rotation);
        const entity peer = zox_get_link(world, e, NetPeerLink);
        if (!zox_valid(peer)) {
            continue;
        }
        const float3 target = zox_getv(peer, NetPosition);
        const float3 offset = float3_sub(target, position->value);
        const float distance = float3_length(offset);
        if (distance > zox_net_body_snap) {
            zox_setv(e, Position3D, target);
            velocity->value = float3_zero;
        } else {
            float3 v = float3_scale(offset, zox_net_body_follow);
            const float speed = float3_length(v);
            if (speed > zox_net_body_max_speed) {
                v = float3_scale(v, zox_net_body_max_speed / speed);
            }
            velocity->value = v;
        }
        rotation->value = quaternion_slerp(rotation->value, zox_getv(peer, NetRotation), turn);
    }
    zox_sys_on_end();
} zoxd_system(net_body_follow_system);

// a peer's body dressed as a player's is (character_player_equips_system): the realm's first hat, shirt, shorts, shoes
//  - main thread: it spawns their items
void net_body_equips_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateCharacter);
    zox_sys_out(BodyDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateCharacter, state);
        zox_sys_o(BodyDirty, dirty);
        if (state->value != zox_dirty_end) {
            continue;
        }
        const entity realm = zox_get_link(world, e, RealmLink);
        const entity chest_slot = zox_get_child_by_id(world, e, zox_id(Body));
        if (!zox_valid(chest_slot)) {
            continue;
        }
        byte body_updated = 0;
        body_updated |= equip_realm_item(world, e, realm, chest_slot, zox_id(HatSlot), zox_id(Hat));
        body_updated |= equip_realm_item(world, e, realm, chest_slot, zox_id(ShirtSlot), zox_id(Shirt));
        body_updated |= equip_realm_item(world, e, realm, chest_slot, zox_id(ShortsSlot), zox_id(Shorts));
        body_updated |= equip_realm_item(world, e, realm, chest_slot, zox_id(ShoeSlot), zox_id(Shoes));
        if (body_updated) {
            dirty->value = zox_generate_body_start;
        }
    }
    zox_sys_on_end();
} zoxd_system(net_body_equips_system);
