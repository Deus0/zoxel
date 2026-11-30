extern entity spawn_pickup_basic(ecs*, float3);
extern float item_pickup_scale;
extern entity2 spawn_pickup_block(ecs*, entity, float3, float);
extern entity spawn_item_world(ecs*, entity, entity, float3, float);
extern entity spawn_item_world_from_meta(ecs*, entity, entity, float3, float);

extern entity BodyPart;

// TODO: Move this over to Pickups

// a dying character's body parts, rarely one dropped, more rarely two (it dropped its whole body, the user, 2026-11-23)
//  - roll is 0 to 99; its other items (gear, its inventory) all drop
#define drop_body_part_chance 8         // in a hundred, one part
#define drop_body_parts_two_chance 2    // in a hundred, two
static inline byte body_parts_dropped(int roll) {
    return roll < drop_body_parts_two_chance ? 2 : roll < drop_body_part_chance ? 1 : 0;
}

// NOTE: For now we just drop BlockItems!
// we should drop from actions too!
// TODO: Reparent the item to the new world item object
// proces if i die
void character_item_drop_system(iter* it) {
    byte dbg_log = 0;
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        uint capacity = zox_children_capacity;
        entity items[capacity];
        uint items_length = zox_get_children_by_id(
            world,
            e,
            items,
            capacity,
            zox_id(Item));
        if (!items_length) {
            continue;
        }
        if (dbg_log) {
            zox_log("Character dropping [%i] items", items_length);
        }
        entity realm = zox_get_link(world, e, RealmLink);
        // its body parts kept aside, a few picked at random to drop (body_parts_dropped)
        entity parts[capacity];
        uint parts_length = 0, kept = 0;
        for (uint j = 0; j < items_length; j++) {
            if (zox_valid(items[j]) && zox_has_id(items[j], BodyPart)) {
                parts[parts_length++] = items[j];
            } else {
                items[kept++] = items[j];
            }
        }
        for (byte k = body_parts_dropped(zox_rand() % 100); k && parts_length; k--) {
            const uint pick = zox_rand() % parts_length;
            items[kept++] = parts[pick];
            parts[pick] = parts[--parts_length];
        }
        items_length = kept;
        for (int j = 0; j < items_length; j++) {
            entity item = items[j];
            if (!zox_valid(item)) {
                continue;
            }
            spawn_item_world(
                world,
                realm,
                item,
                position->value,
                item_pickup_scale);
            if (dbg_log) {
                zox_log("  - [%s]", zox_getn(item));
            }
        }
        // destroy voxel sound
        // spawn_sound_generated(world, prefab_sound_generated, instrument_piano, note_frequencies[24 + zox_rand() % 6], 0.4, 1.2f * get_volume_sfx());
    }
    zox_sys_on_end();
} zoxd_system(character_item_drop_system);

// SpawnS a pickup when removed
// TODO: This has 17ms try optimize it?
void terrain_item_drop_system(iter* it) {
    byte dbg_log = 0;
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelNodeQueue);
    zox_sys_in(Position3D);
    zox_sys_in(BlockScale);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxelNodeQueue, drops);
        zox_sys_i(Position3D, position);
        zox_sys_i(BlockScale, scale);
        if (!drops->count) {
            continue;
        }
#ifdef zox_safety_checks
        if (!scale->value) {
            zox_loge("Block Scale 0 in chunk [%s]",
                zox_getn(e));
            continue;
        }
#endif
        entity terrain = zox_get_parent(world, e);
#ifdef zox_safety_checks
        if (!zox_valid(terrain)) {
            zox_loge("Terrain Invalid [TerrainItemDropSystem]");
            continue;
        }
#endif
        entity realm = zox_get_parent(world, terrain);
#ifdef zox_safety_checks
        if (!zox_valid(realm)) {
            zox_loge("Realm Invalid [TerrainItemDropSystem]");
            continue;
        }
#endif
        const BlockLinks* blocks = zox_get(realm, BlockLinks);
        for (int j = drops->count - 1; j >= 0; j--) {
            VoxelNodeUpdate update = drops->ptr[j];
            // flowing water's own edits (filling, draining) drop nothing, nor its room's (the player who broke it
            //  got the drop, on its own machine)
            if (update.state != zox_voxel_queue_post || update.flowed || update.origin == zox_voxel_origin_net) {
                continue;
            }
            byte voxel = update.old_value;
            if (!voxel) {
                // zox_loge("Voxel Dropped is Air at [%ix%ix%i]", update.position.x, update.position.y, update.position.z);
                continue;
            }
            entity block = blocks->value[voxel - 1];
            if (!zox_valid(block)) {
                zox_loge("TerrainDrop: Block Invalid [%i]",
                    voxel - 1);
                continue;
            }
            // a part of a bed or door: the rest goes too, only its base drops it
            if (!update.value) {
                multi_block_removed(world, terrain, realm, chunk_block_position(world, e, update.position), voxel, update.old_data);
            }
            if (zox_has(block, BlockFiller) || zox_has(block, BlockWaterFlowing)) {
                continue;
            }
            entity block_item = zox_get_link(world, block, ItemLink);
            if (!zox_valid(block_item)) {
                zox_logv("block [%s] has no item, dropping nothing", zox_get_name(block));
                continue;
            }
            float3 positionf = byte3_to_float3(update.position);
            float3_scale_p(&positionf, scale->value);
            float3_add_float3_p(&positionf, position->value); // chunk
            float3_add_float3_p(&positionf, float3_single(scale->value * 0.5f));
            // get positionf from local position and depth
            entity pickup = spawn_item_world_from_meta(
                world,
                realm,
                block_item,
                positionf,
                item_pickup_scale);
            /*entity pickup = spawn_pickup_block(
                world,
                block,
                positionf,
                item_pickup_scale).x;*/
            if (pickup) {
                zox_setv(pickup, Quantity, 1);
                zox_link(world, pickup, ItemLink, block_item);
            }
            if (dbg_log) {
                zox_log("Spawned block pickup at [%fx%fx%f] scale [%f]",
                    positionf.x,
                    positionf.y,
                    positionf.z,
                    scale->value);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(terrain_item_drop_system);

