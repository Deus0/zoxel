// tst: npc_clothes, town humanoids wear shirt and shorts variants chosen by their own seeds
//  - a realm of its own, villagers in the void; every outfit matches its seed, several variants appear, and the same
//    seed repeats its outfit; a non-villager humanoid keeps its clothes slots empty
//  - run: bash bsh/tst.sh npc_clothes
#define zox_tst_nc_count 17
entity zox_tst_nc_npcs[zox_tst_nc_count];
entity zox_tst_nc_outsider = 0;
byte zox_tst_nc_spawned = 0;

static inline lint zox_tst_nc_seed(byte i) {
    return i == zox_tst_nc_count - 1 ? 1000 : 1000 + i * 7919;
}

static inline byte zox_tst_nc_built(ecs* world, entity npc) {
    if (!zox_valid(npc) || zox_getv(npc, BodyDirty) != zox_generate_body_end) {
        return 0;
    }
    const entity body = zox_get_link(world, npc, VoxLink);
    return zox_valid(body) && zox_tst_count_voxels(zox_get(body, VoxelNode)) > 0;
}

byte zox_tst_npc_clothes_ready(ecs* world) {
    entity realm, terrain;
    if (!zox_tst_npc_world(world, &realm, &terrain)) {
        return 0;
    }
    zox_tst_waiting = "the villagers' seeded clothes";
    if (!zox_tst_nc_spawned) {
        const entity humanoid = zox_tst_realm_humanoid(world, realm);
        for (byte i = 0; i < zox_tst_nc_count; i++) {
            const float3 position = { zox_tst_npc_void.x + 2 * (i % 6), zox_tst_npc_void.y,
                zox_tst_npc_void.z + 2 * (i / 6) };
            zox_tst_nc_npcs[i] = spawn_character3_npc(world, humanoid, realm, terrain, zox_tst_nc_seed(i),
                1, 0, position, quaternion_identity, NULL);
            zox_add(zox_tst_nc_npcs[i], DisableMovement);
        }
        zox_tst_nc_outsider = spawn_character3_npc(world, prefab_character3_skeleton_npc, realm, terrain,
            1000, 1, 0, zox_tst_npc_void, quaternion_identity, NULL);
        zox_add(zox_tst_nc_outsider, DisableMovement);
        zox_tst_nc_spawned = 1;
        return 0;
    }
    for (byte i = 0; i < zox_tst_nc_count; i++) {
        if (!zox_tst_nc_built(world, zox_tst_nc_npcs[i])) {
            return 0;
        }
    }
    return zox_tst_nc_built(world, zox_tst_nc_outsider);
}

void zox_tst_npc_clothes_check(ecs* world) {
    const entity realm = zox_tst_world_realm;
    entity realm_items[256];
    const uint realm_count = zox_get_children_by_id(world, realm, realm_items, 256, zox_id(Item));
    entity shirts[zox_tst_nc_count], shorts[zox_tst_nc_count];
    int shirt_count = 0, shorts_count = 0;
    for (byte i = 0; i < zox_tst_nc_count; i++) {
        const entity npc = zox_tst_nc_npcs[i];
        const entity chest = zox_valid(npc) ? zox_get_child_by_id(world, npc, zox_id(Body)) : 0;
        const entity shirt_slot = get_equip_slot_in_children(world, chest, zox_id(ShirtSlot));
        const entity shorts_slot = get_equip_slot_in_children(world, chest, zox_id(ShortsSlot));
        const entity shirt = zox_get_link(world, shirt_slot, DataLink);
        const entity shorts_item = zox_get_link(world, shorts_slot, DataLink);
        byte shirt_index, shorts_index;
        zoxel_town_outfit(zox_tst_nc_seed(i), &shirt_index, &shorts_index);
        const entity expected_shirt = find_slot_type_index(world, realm_items, realm_count, zox_slot_shirt, shirt_index);
        const entity expected_shorts = find_slot_type_index(world, realm_items, realm_count, zox_slot_shorts, shorts_index);
        const entity shirt_base = zox_get_prefab(world, shirt);
        const entity shorts_base = zox_get_prefab(world, shorts_item);
        zox_tst_check(zox_valid(shirt) && zox_has(shirt, Shirt) && zox_has(shirt, EquipItem),
            "villager [%i] has no shirt", i);
        zox_tst_check(zox_valid(shorts_item) && zox_has(shorts_item, Shorts) && zox_has(shorts_item, EquipItem),
            "villager [%i] has no shorts", i);
        zox_tst_check(shirt_base == expected_shirt, "villager [%i]'s shirt isn't its seed's [%i]", i, shirt_index);
        zox_tst_check(shorts_base == expected_shorts, "villager [%i]'s shorts aren't its seed's [%i]", i, shorts_index);
        zox_log("[tst] villager [%i] seed [%li]: [%s], [%s]", i, zox_tst_nc_seed(i), zox_get_name(shirt), zox_get_name(shorts_item));
        byte seen = 0;
        for (int j = 0; j < shirt_count; j++) {
            seen |= shirts[j] == shirt_base;
        }
        if (!seen) {
            shirts[shirt_count++] = shirt_base;
        }
        seen = 0;
        for (int j = 0; j < shorts_count; j++) {
            seen |= shorts[j] == shorts_base;
        }
        if (!seen) {
            shorts[shorts_count++] = shorts_base;
        }
    }
    const entity first_chest = zox_get_child_by_id(world, zox_tst_nc_npcs[0], zox_id(Body));
    const entity last_chest = zox_get_child_by_id(world, zox_tst_nc_npcs[zox_tst_nc_count - 1], zox_id(Body));
    const entity first_shirt = zox_get_link(world, get_equip_slot_in_children(world, first_chest, zox_id(ShirtSlot)), DataLink);
    const entity last_shirt = zox_get_link(world, get_equip_slot_in_children(world, last_chest, zox_id(ShirtSlot)), DataLink);
    const entity first_shorts = zox_get_link(world, get_equip_slot_in_children(world, first_chest, zox_id(ShortsSlot)), DataLink);
    const entity last_shorts = zox_get_link(world, get_equip_slot_in_children(world, last_chest, zox_id(ShortsSlot)), DataLink);
    zox_tst_check(zox_get_prefab(world, first_shirt) == zox_get_prefab(world, last_shirt),
        "the same npc seed chose two shirts");
    zox_tst_check(zox_get_prefab(world, first_shorts) == zox_get_prefab(world, last_shorts),
        "the same npc seed chose two shorts");
    zox_log("[tst] [metric] npc_clothes [%i] shirt variants, [%i] shorts variants", shirt_count, shorts_count);
    zox_tst_check(shirt_count > 1, "only one shirt variant was chosen");
    zox_tst_check(shorts_count > 1, "only one shorts variant was chosen");
    const entity chest = zox_get_child_by_id(world, zox_tst_nc_outsider, zox_id(Body));
    const entity shirt = zox_get_link(world, get_equip_slot_in_children(world, chest, zox_id(ShirtSlot)), DataLink);
    const entity shorts_item = zox_get_link(world, get_equip_slot_in_children(world, chest, zox_id(ShortsSlot)), DataLink);
    zox_tst_check(!zox_valid(shirt) && !zox_valid(shorts_item), "a non-villager humanoid received town clothes");
}

void zox_tsts_npc_clothes(ecs* world) {
    zox_tst_add("npc_clothes", zox_tst_npc_clothes_ready, zox_tst_npc_clothes_check, 120);
    zox_tst_set_setup("npc_clothes", NULL, 1);
}
