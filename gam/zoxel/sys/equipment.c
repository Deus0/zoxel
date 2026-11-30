#define zoxel_shirt_variants 4
#define zoxel_shorts_variants 3

// NOTE: Something disposes of Model when Realm Dies
//  - We clone the model here otherwise it crashes on second Realm spawn (reload game)
entity spawn_realm_model_item_filename(
    ecs* world,
    entity realm,
    const char* name,
    const char* vox_name,
    byte slot)
{
    entity model_base = string_hashmap_get(
        files_hashmap_voxes,
        new_string_data(vox_name));
    if (!zox_valid(model_base)) {
        zox_log("Model [%s] Not Found", vox_name);
        return 0;
    }
    byte model_depth = zox_getv(model_base, MaxRenderDepth);
    if (block_depth < model_depth) {
        model_depth = block_depth;
    }
    // NOTE: Texture bakes from the voxels, reduced to model_depth
    entity vox = get_model_vox(world, model_base);
    if (!zox_valid(vox)) {
        zox_log("Model [%s] has no Vox Model", vox_name);
        return 0;
    }
    // clone model
    entity model = zox_ins(world, model_base);
    zox_set_parent(world, model, realm);
    // Spawn Texture
    short length = octree_size(model_depth);
    entity texture = spawn_texture_from_vox(
        world,
        vox,
        byte2_single(length),
        direction_front);
    zox_set_unique_name(texture, vox_name);
    zox_set_parent(world, texture, realm);
    // Spawn Item
    entity e2 = spawn_realm_item_equip(
        world,
        realm,
        model,
        texture,
        name,
        slot);
    zox_set_unique_name(e2, vox_name);
    zox_setv(e2, MaxRenderDepth, model_depth);
    return e2;
}

// the size in body voxels of a realm part, from its blueprint scale (gam/zoxel/sys/body_parts.c)
//  - a fill spans its blueprint size and one, parts at the limbs' depth (block_depth) are half that, the chest's all of it
static inline byte3 body_part_voxels(float3 scale, byte half) {
    const byte3 size = byte3_add(byte3_scale3f(byte3_single(octree_size(nodegraph_max_depth)), scale), byte3_single(1));
    return half ? (byte3) { (size.x + 1) / 2, (size.y + 1) / 2, (size.z + 1) / 2 } : size;
}

// the realm's cloth and trim colours for a piece of gear, from its seed, against the realm's skin (realm_skin_hsv):
//  dull (low saturation), a hue away from the skin's, light on dark skin and dark on light, the trim the cloth's hue
//  the other way (it stands out from it)
static inline void realm_gear_colors(lint realm_seed, lint seed, color* cloth, color* trim) {
    const float3 skin = realm_skin_hsv(realm_seed);
    const float hue = fmodf(skin.x + seed_range(seed, 120, 240), 360);
    const byte light = skin.z < 44;
    const float value = light ? seed_range(seed * 3, 50, 62) : seed_range(seed * 3, 20, 32);
    *cloth = color_rgb_to_color(hsv_to_color_rgb((float3) { hue, seed_range(seed * 5, 14, 30), value }));
    *trim = color_rgb_to_color(hsv_to_color_rgb((float3) { hue, seed_range(seed * 7, 10, 22), light ? value - 22 : value + 22 }));
}

// cubey gear, from blueprints at the chest's depth (body_parts.c), so its voxels line up with the body's
static inline entity spawn_realm_gear(ecs* world, entity realm, lint seed, const char* name, byte slot_type, entity blueprint) {
    return spawn_realm_item_equip_blueprint(world, realm, seed, block_depth + 1, name, slot_type, blueprint);
}

// a realm shirt from a blueprint: margin its looseness over the chest, sleeve whether it has sleeves
entity spawn_realm_shirt(ecs* world, entity realm, const char* name, lint seed_shift, byte margin, byte sleeve) {
    const byte3 chest_nsize = byte3_scale3f(byte3_single(octree_size(nodegraph_max_depth)), player_chest_scale);
    chest_blob blobs[chest_blobs_count];
    get_chest_blobs(chest_nsize, blobs);
    const byte chest_width = 2 * blobs[2].radius.x + 1;
    const byte chest_height = blobs[1].center.y + blobs[1].radius.y + 1;
    // the shoulders, where they sit on it (character_body_spawn_system): centred, then up and dug in
    const byte3 shoulder_size = body_part_voxels((float3) { 0.6f, 0.4f, 0.4f }, 1);
    const byte shoulder_y = body_to_gear_blueprint(body_shoulder_offset_y()) + (chest_height - shoulder_size.y) / 2;
    // out past the chest to the shoulder's tip (capped, the shirt fits in its blueprint)
    const byte dig = body_to_gear_blueprint(body_shoulder_dig());
    const byte max_reach = (octree_size(nodegraph_max_depth) - chest_width - 2 * margin) / 2;
    const byte reach = !sleeve ? 0 : shoulder_size.x - dig < max_reach ? shoulder_size.x - dig : max_reach;
    // the upper arm hangs under the shoulder's tip: centred on it, its PartOffset out
    const byte3 bicep_size = body_part_voxels((float3) { 0.36f, 0.52f, 0.36f }, 1);
    const int arm_x = (shoulder_size.x - bicep_size.x) / 2 - body_to_gear_blueprint(1);
    const byte drop = bicep_size.y / 3;
    const lint seed = zox_getv(realm, Seed) * seed_shift;
    color cloth, trim;
    realm_gear_colors(zox_getv(realm, Seed), seed, &cloth, &trim);
    const entity blueprint = spawn_blueprint_shirt(world, chest_nsize, shoulder_size, shoulder_y, nodegraph_max_depth,
        cloth, trim, margin, reach, arm_x > 0 ? arm_x : 0, bicep_size.x, drop);
    const entity shirt = spawn_realm_gear(world, realm, seed, name, zox_slot_shirt, blueprint);
    zox_add(shirt, Shirt);
    return shirt;
}

// realm shorts: over the hips, a leg down over each thigh (zox_shorts_leg long, the shorts slot's PartOffset)
entity spawn_realm_shorts(ecs* world, entity realm, const char* name, lint seed_shift, byte margin) {
    const byte3 hips_size = body_part_voxels((float3) { 0.92f, 0.4f, 0.6f }, 1);
    const byte3 thigh_size = body_part_voxels((float3) { 0.42f, 0.76f, 0.42f }, 1);
    // the thighs' corners in the hips (bottom anchor, their PartOffset), a leg's corner is its thigh's in the shorts
    const byte thigh_offset = body_to_gear_blueprint(octree_size(block_depth) / 4);
    const byte thigh_x = (hips_size.x - thigh_size.x) / 2;
    const byte2 legs_x = { thigh_x - thigh_offset, thigh_x + thigh_offset };
    const lint seed = zox_getv(realm, Seed) * seed_shift;
    color cloth, trim;
    realm_gear_colors(zox_getv(realm, Seed), seed, &cloth, &trim);
    const entity blueprint = spawn_blueprint_shorts(world, hips_size, thigh_size, legs_x, nodegraph_max_depth,
        cloth, trim, margin, zox_shorts_leg);
    const entity shorts = spawn_realm_gear(world, realm, seed, name, zox_slot_shorts, blueprint);
    zox_add(shorts, Shorts);
    return shorts;
}

// realm shoes: one shoe, worn on each foot, its toe as tall as the foot, its heel a voxel up the ankle
entity spawn_realm_shoes(ecs* world, entity realm, const char* name, lint seed_shift, byte margin) {
    const byte3 foot_size = body_part_voxels(player_foot_scale, 1);
    const byte height = foot_size.y + 1;
    const lint seed = zox_getv(realm, Seed) * seed_shift;
    color cloth, trim;
    realm_gear_colors(zox_getv(realm, Seed), seed, &cloth, &trim);
    const entity blueprint = spawn_blueprint_shoe(world, foot_size, nodegraph_max_depth, cloth, trim, margin, height);
    const entity shoes = spawn_realm_gear(world, realm, seed, name, zox_slot_shoes, blueprint);
    zox_add(shoes, Shoes);
    return shoes;
}

// NOTE: Spawns Gear from different vox files
void equips_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateRealm);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateRealm, state);
        if (state->value != zox_generate_realm_items) {
            continue;
        }
        {
            entity hatty = spawn_realm_model_item_filename(
                world,
                e,
                "Hatty",
                "hatty",
                zox_slot_hat);
            zox_add(hatty, Hat);
        }
        {
            entity fancyhat = spawn_realm_model_item_filename(
                world,
                e,
                "Magician Hat",
                "cavalier_hat",
                zox_slot_hat);
            zox_add(fancyhat, Hat);
        }
        {
            entity tophat = spawn_realm_model_item_filename(
                world,
                e,
                "Top Hat",
                "top_hat",
                zox_slot_hat);
            zox_add(tophat, Hat);
        }
        // cubey gear, generated from blueprints like body parts (doc/tech/body_equips.md): the first of each is worn by players
        spawn_realm_shirt(world, e, "Shirt", 4441, 0, 1);   // with sleeves over the shoulders
        spawn_realm_shirt(world, e, "Vest", 5557, 0, 0);    // sleeveless, the player's spare shirt
        spawn_realm_shirt(world, e, "Loose Shirt", 6991, 1, 1);
        spawn_realm_shirt(world, e, "Loose Vest", 7919, 1, 0);
        spawn_realm_shorts(world, e, "Shorts", 6673, 0);
        spawn_realm_shorts(world, e, "Loose Shorts", 8887, 1);
        spawn_realm_shorts(world, e, "Town Shorts", 9973, 0);
        spawn_realm_shoes(world, e, "Shoes", 7789, 1);
        zox_logv("Realm [bodys] [X] spawned.");
    }
    zox_sys_on_end();
} zoxd_system(equips_realm_spawn_system);

// each villager's outfit comes from its own seed, independently of spawn order and the global random stream
static inline void zoxel_town_outfit(lint seed, byte* shirt, byte* shorts) {
    *shirt = seed_range((uint) seed, 0, zoxel_shirt_variants);
    *shorts = seed_range((uint) seed + 0x9E3779B9u, 0, zoxel_shorts_variants);
}

void character_npc_equips_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateCharacter);
    zox_sys_in(Seed);
    zox_sys_out(BodyDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateCharacter, state);
        zox_sys_i(Seed, seed);
        zox_sys_o(BodyDirty, dirty);
        if (state->value != zox_dirty_end) {
            continue;
        }
        const entity realm = zox_get_link(world, e, RealmLink);
        const entity chest_slot = zox_get_child_by_id(world, e, zox_id(Body));
        if (!zox_valid(realm) || !zox_valid(chest_slot)) {
            continue;
        }
        entity realm_items[256];
        const uint count = zox_get_children_by_id(world, realm, realm_items, 256, zox_id(Item));
        byte shirt_index, shorts_index;
        zoxel_town_outfit(seed->value, &shirt_index, &shorts_index);
        const entity shirt = find_slot_type_index(world, realm_items, count, zox_slot_shirt, shirt_index);
        const entity shorts = find_slot_type_index(world, realm_items, count, zox_slot_shorts, shorts_index);
        byte body_updated = equip_item(world, e, chest_slot, zox_id(ShirtSlot), shirt);
        body_updated |= equip_item(world, e, chest_slot, zox_id(ShortsSlot), shorts);
        if (body_updated) {
            dirty->value = zox_generate_body_start;
        }
    }
    zox_sys_on_end();
} zoxd_system(character_npc_equips_system);
