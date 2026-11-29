// NOTE: This is for chunks handling incoming damages
// TODO: Refactor Health to remove from chunk instead of here
void block_damage_queue_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    color popup_color = (color) { 255, 0, 0, 255 };
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChunkPosition);
    zox_sys_in(VoxelNode);
    zox_sys_in(NodeDepth);
    zox_sys_out(BlockDamageQueue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e()
        zox_sys_i(ChunkPosition, chunk_position);
        zox_sys_i(VoxelNode, voxel_octree);
        zox_sys_i(NodeDepth, depth);
        zox_sys_o(BlockDamageQueue, queue);
        if (!queue->count) {
            continue;
        }
        entity manager = zox_get_link(world, e, BlockManagerLink);
        if (!zox_valid(manager)) {
            continue;
        }
        const BlockLinks* blocks = zox_get(manager, BlockLinks);
        while (queue->count) {
            BlockDamageUpdate update = remove_BlockDamageQueue(queue);
            byte index = getv_VoxelNode(voxel_octree, depth->value, update.position);
            if (!index || index - 1 >= blocks->length) {
                continue;
            }
            entity meta = blocks->value[index - 1];
            // TODO: Check the depth matches MaxDepth
            // TODO: Grab meta again here using lookup table, reduce cache
            if (zox_has(meta, BlockInvinsible)) {
                // cannot destroy voxel sound
                spawn_sound_effect(world, sound_effect_block_hard, 0);
                continue;
            }
            // effect our terrain here
            byte3 position = update.position;
            entity chunk = e;
            // First check Vode:
            zox_mut_begin(chunk, VoxelNode, root);
            VoxelNode* leaf = open_VoxelNode(root, depth->value, position); //  getm
            // TODO: Subdivide Octree if not lowest level! we need it at lowest level for destruction
            if (!leaf) {
                zox_loge("Leaf is null in melee system");
                continue;
            }
            byte linked = is_linked_VoxelNode(leaf);
            entity world_block = 0;
            if (linked) {
                world_block = get_entity_VoxelNode(leaf);
            }
            // its centre: the popup and its cracks
            entity terrain = zox_get_parent(world, e);
            byte terrain_depth = zox_getv(terrain, NodeDepth);
            float terrain_block_scale = zox_getv(terrain, BlockScale);
            float3 positionf = local_block_position_to_real_position(
                update.position,
                chunk_position->value,
                terrain_depth,
                terrain_block_scale);
            // its health: a block health's stat (WorldBlock), a block vox's own (grass), or new from its block's range
            byte did_destroy_block = 0;
            const byte is_block_health = zox_valid(world_block) && zox_has(world_block, WorldBlock);
            const entity health_stat = is_block_health ? block_health_stat(world, world_block) : 0;
            float block_health;
            float start_health = 0;
            if (is_block_health && zox_valid(health_stat)) {
                block_health = zox_getv(health_stat, StatValue);
            } else if (zox_valid(world_block) && zox_has(world_block, StatValue)) {
                block_health = zox_getv(world_block, StatValue);
            } else {
                const float2 health_start_range = zox_has(meta, BlockHealth) ? zox_getv(meta, BlockHealth) :
                    (float2) { 1, 1 };
                start_health = randf_range(health_start_range.x, health_start_range.y);
                block_health = start_health;
            }
            block_health -= update.damage;
            if (block_health <= 0) {
                if (zox_valid(world_block)) {
                    if (dbg_log) {
                        zox_log("Disposing of Block [%s]", zox_get_name(world_block));
                    }
                    // its cracks play on to black and pop, then its health (and its stats) go
                    if (is_block_health) {
                        block_crack_break(world, world_block);
                    }
                    zox_delete(world_block);
                    dispose_node_link_VoxelNode(leaf);
                    zox_mut_end(chunk, VoxelNode);
                }
                // finally remove from chunk
                zox_muter(chunk, VoxelNodeQueue, queue);
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) {
                    .value = 0,
                    .position = position,
                    .origin = zox_voxel_origin_player,  // broken by a hit: shared with its room
                });
                did_destroy_block = 1;
            } else if (!zox_valid(world_block)) {
                // its health, its regen and its cracks
                world_block = spawn_block_health(world, chunk, meta, index, position, block_health, start_health,
                    positionf, terrain_block_scale, block_crack_local(update.hit, positionf, terrain_block_scale),
                    update.normal);
                link_node_VoxelNode(leaf, world_block);
                zox_mut_end(chunk, VoxelNode);
                if (dbg_log) {
                    zox_log("- New Block Health [%s]:%f", zox_get_name(world_block), block_health);
                }
            } else if (is_block_health && zox_valid(health_stat)) {
                zox_muter(health_stat, StatValue, health);
                health->value = block_health;
                // its cracks: a new one where it hit (unless one's near), their frame (block_health_event)
                block_crack_hit(world, block_health_crack(world, world_block),
                    block_crack_local(update.hit, positionf, terrain_block_scale), update.normal);
                zox_add(health_stat, Dirty);
                if (dbg_log) {
                    zox_log("- Block Health [%s]:%f", zox_get_name(world_block), block_health);
                }
            } else {
                // a block vox (grass): its own health, no cracks
                zox_set(world_block, StatValue, { block_health });
                if (dbg_log) {
                    zox_log("- Block Vox Health [%s]:%f", zox_get_name(world_block), block_health);
                }
            }
            // add health to block child
            // destroy voxel sound
            // what the block is made of (its realm hit sound), and a chime when it breaks
            spawn_hit_sound_at(world, meta, sound_effect_block_damage, positionf);
            if (did_destroy_block) {
                spawn_sound_effect_at(world, sound_effect_block_break, positionf);
            }
            // hit block popup
            // float3 positionf = raycast->positionf;
            float range_xz = terrain_block_scale / 4.0f;
            positionf.x += randf_range(-range_xz, range_xz);
            positionf.z += randf_range(-range_xz, range_xz);
            positionf.y += randf_range(terrain_block_scale / 2.0f, terrain_block_scale);
            char popup_text[64];
            sprintf(popup_text, "%i", (int) floor(update.damage));
            spawn_popup3_easy(
                world,
                popup_text,
                popup_color,
                positionf,
                zox_popup_scale,
                randf_range(4, 8));
            if (dbg_log) {
                // zox_log("User [%s] hit block at []", zox_get_name(user));
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(block_damage_queue_system);
