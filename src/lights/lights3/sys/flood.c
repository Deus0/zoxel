// -> for each neighbor, we have 6
//      -> If out of bounds:
//          ->wrap position, add to queue, we can get the light and voxel though to check if meets conditions
//      -> otherwise
//          -> check if air
//              -> if air we check light
//                  -> if light less than current (decayed light) we set it and propogate there
//          -> if not air, i.e. solid, of course light doesnt go through solid you twat
// NOTE: Stop setting neighbor data, thats const, you are literally corrupting memory
static inline byte flood_light(
    spinlock* lightlock,
    spinlock** neighbor_locks,
    const VoxelNode* voxels,
    const ActiveOctree* actives,
    LightOctree* lights,
    const VoxelNode* neighbor_voxels[6],
    const ActiveOctree* neighbor_actives[6],
    const LightOctree* neighbor_lights[6],
    LightQueue* n_queues[6],
    byte depth,
    byte3 positionl,
    byte light,
    byte distance,
    byte min_light,
    byte air_decay,
    const byte* solidity,
    const byte* liquids,
    uint* flooded,
    byte channel)       // its light's: zox_light_sky or zox_light_block, the trees given are its
{
    byte dirty = 0;
    if (!voxels || !lights || distance == 0 || light <= min_light) {
        return dirty;
    }
    (*flooded)++;
    byte length = octree_size(depth) - 1;
    for (byte dir = 0; dir < 6; dir++) {
        byte3 pos = positionl;
        byte oob = 0;
        // move with wrap into neighbor-local coords
        switch (dir) {
            case 0: if (pos.x > 0) pos.x--; else { pos.x = length; oob = 1; } break;
            case 1: if (pos.x < length) pos.x++; else { pos.x = 0; oob = 1; } break;
            case 2: if (pos.y > 0) pos.y--; else { pos.y = length; oob = 1; } break;
            case 3: if (pos.y < length) pos.y++; else { pos.y = 0;    oob = 1; } break;
            case 4: if (pos.z > 0) pos.z--; else { pos.z = length; oob = 1; } break;
            case 5: if (pos.z < length) pos.z++; else { pos.z = 0;    oob = 1; } break;
        }
        if (oob) {
            // Cross Chunk: READ neighbor if present, never write it
            const VoxelNode* neighbor_voxels2 = neighbor_voxels[dir];
            const LightOctree* neighbor_lights2 = neighbor_lights[dir];
            spinlock* neighbor_lock = neighbor_locks[dir];
            LightQueue* nqueue = n_queues[dir];
            if (!neighbor_voxels2 ||
                !neighbor_lights2 ||
                !neighbor_lock ||
                !nqueue)
            {
                continue;
            }
            // solid → no propagation
            byte neighbor_voxel = getv_VoxelNode(
                neighbor_voxels2,
                depth,
                pos);
            if (light_stops(solidity, neighbor_actives[dir], depth, neighbor_voxel, pos)) {
                continue; // solid: hard stop
            }
            // air decay, more into water
            byte decayed_light = light_flood_decay(light, neighbor_voxel, liquids, air_decay, min_light);
            if (decayed_light <= min_light) {
                continue;
            }
            // only queue if it improves neighbor
            spin_lock(neighbor_lock);
            byte current_light = getv_LightOctree(
                neighbor_lights2,
                depth,
                pos);
            spin_unlock(neighbor_lock);
            if (decayed_light <= current_light) {
                continue;
            }
            // Add to neighbor queue
            spin_lock(&nqueue->lock);
            a_LightQueue(nqueue,
                (LightUpdate) {
                    .light = decayed_light,
                    .pos = pos,
                    .depth = depth,
                    .distance = distance - 1,
                    .channel = channel,
                    .spread = dir + 1     // where from: its light then is checked against its light when it floods
                });
            spin_unlock(&nqueue->lock);
            continue;
        }
        // --- In-chunk: READ voxel, WRITE light in our own chunk only. ---
        byte voxel = getv_VoxelNode(voxels, depth, pos);
        if (light_stops(solidity, actives, depth, voxel, pos)) {
            continue;
        }
        byte decayed_light = light_flood_decay(light, voxel, liquids, air_decay, min_light);
        spin_lock(lightlock);
        byte current_light = getv_LightOctree(
            lights,
            depth,
            pos);
        spin_unlock(lightlock);
        if (decayed_light <= current_light) {
            continue;
        }
        zox_logv("     + Light Flooded [%ix%ix%i] l[%i] dist[%i]",
            pos.x,
            pos.y,
            pos.z,
            decayed_light,
            distance);
        spin_lock(lightlock);
        set_LightOctree(lights, depth, pos, decayed_light);
        spin_unlock(lightlock);
        dirty = 1;
        flood_light(
            lightlock,
            neighbor_locks,
            voxels,
            actives,
            lights,
            neighbor_voxels,
            neighbor_actives,
            neighbor_lights,
            n_queues,
            depth,
            pos,
            decayed_light,
            distance - 1,
            min_light,
            air_decay,
            solidity,
            liquids,
            flooded,
            channel);
    }
    return dirty;
}


void light_flood_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_budget(light_flood, zox_light_flood_budget_ms);
    uint flooded = 0;
    uint flooded_checked = 0;   // floods since the time was last checked
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelNode);
    zox_sys_in(ChunkNeighbors);
    zox_sys_out(LightLock);
    zox_sys_out(LightQueue);
    zox_sys_out(LightOctree);
    zox_sys_out(BlockLightOctree);
    zox_sys_out(LightOctreeDirty);
    entity realm = 0;
    byte solidity[zox_light_solidity_length];
    memset(solidity, 1, zox_light_solidity_length);
    entity liquids_realm = 0;
    byte liquids[zox_light_solidity_length];
    memset(liquids, 0, zox_light_solidity_length);
    for (int i = 0; i < it->count; i++) {
        if (zox_sys_budget_spent(light_flood)) {
            break;
        }
        zox_sys_e();
        zox_sys_i(VoxelNode, root_vnode);
        zox_sys_i(ChunkNeighbors, neighbors);
        zox_sys_o(LightLock, lightlock);
        zox_sys_o(LightQueue, light_queue);
        zox_sys_o(LightOctree, sky_lnode);
        zox_sys_o(BlockLightOctree, block_lnode);
        zox_sys_o(LightOctreeDirty, light_node_dirty);
        spin_lock(&light_queue->lock);
        byte has_light = light_queue->count != 0;
        spin_unlock(&light_queue->lock);
        if (!has_light) {
            continue;
        }
        // NOTE: Check Blocks Caches
        update_light_solidity(
            world,
            zox_get_link(world, e, BlockManagerLink),
            &realm,
            solidity);
        update_light_liquids(world, zox_get_link(world, e, BlockManagerLink), &liquids_realm, liquids);
        const VoxelNode* neighbor_voxels[6];
        const LightOctree* neighbor_lights_of[2][6];     // each channel's
        spinlock* neighbor_locks[6];
        fetch_neightbor_voxel_nodes(
            world,
            neighbors,
            neighbor_voxels);
        fetch_neightbor_light_nodes(world, neighbors, neighbor_lights_of[zox_light_sky], zox_light_sky);
        fetch_neightbor_light_nodes(world, neighbors, neighbor_lights_of[zox_light_block], zox_light_block);
        fetch_neighbors_light_locks(
            world,
            neighbors->value,
            neighbor_locks);
        LightQueue* n_light_queues[6];
        fetch_neightbor_propogation_queues(world, neighbors, n_light_queues);
        const ActiveOctree* actives = zox_has(e, ActiveOctree) ? zox_get(e, ActiveOctree) : NULL;
        const ActiveOctree* neighbor_actives[6];
        fetch_neighbor_actives(world, neighbors, neighbor_actives);
        byte dirty = 0;
        byte voxel_octree_depth = zox_getv(e, NodeDepth);
        zox_sys_budget_start(light_flood);
        while (1) {
            // the time checked every 256 floods (a call to the clock each was its own cost)
            if (flooded - flooded_checked >= 256) {
                flooded_checked = flooded;
                if (light_flood_budget_spent + get_time_ms() - light_flood_budget_start >= light_flood_budget_ms) {
                    break;
                }
            }
            spin_lock(&light_queue->lock);
            if (!light_queue->count) {
                spin_unlock(&light_queue->lock);
                break;
            }
            LightUpdate update = remove_LightQueue(light_queue);
            spin_unlock(&light_queue->lock);
            if (zox_disable_flood_fill) {
                continue;
            }
            // TODO: Handle Depth Flood Light Propogation
            if (update.depth != voxel_octree_depth) {
                continue;
            }
            byte3 pos = update.pos;
            short length = octree_size(update.depth);
            if (pos.x >= length || pos.z >= length || pos.y >= length) {
                //  zox_loge("[r_LightQueue] position oob [%ix%ix%i]", pos.x, pos.y, pos.z);
                continue;
            }
            byte voxel = getv_VoxelNode(root_vnode, update.depth, update.pos);
            if (light_stops(solidity, actives, update.depth, voxel, update.pos)) {
                if (dbg_log) {
                    zox_log("[%s]: Light Flood Canceled at [%ix%ix%i] l[%i] flooded [%i]",
                        zox_get_name(e),
                        update.pos.x,
                        update.pos.y,
                        update.pos.z,
                        update.light,
                        flooded);
                }
                continue;
            }
            // its channel's trees: the sky's or blocks'
            LightOctree* root_lnode = update.channel == zox_light_block ? block_lnode : sky_lnode;
            const LightOctree** neighbor_lights = neighbor_lights_of[update.channel == zox_light_block];
            byte current_light = getv_LightOctree(root_lnode, update.depth, update.pos);
            byte spread_light = update.light;
            // spread in from a neighbour at the light its cell had then: no brighter than that cell's light now, a
            //  step on. Gone dark since, the flood's budget had held it past the dark that cleared it and it relit what
            //  the dark took: a lamp removed by a chunk's border stayed lit (tst lamp_light)
            if (update.spread && spread_light > darklight) {
                const byte from = (byte) ((update.spread - 1) ^ 1);
                spinlock* source_lock = neighbor_locks[from];
                if (source_lock) {
                    spin_lock(source_lock);
                }
                const LightOctree* source = get_neighbor_LightOctree(root_lnode, neighbor_lights, from, update.pos, update.depth);
                const byte source_light = source ? source->value : darklight;
                if (source_lock) {
                    spin_unlock(source_lock);
                }
                const byte now = light_flood_decay(source_light, voxel, liquids, light_air_decay, darklight);
                if (now < spread_light) {
                    spread_light = now;
                }
            }
            if (dbg_log) {
                zox_log("[%s]: [%s] ^ Light Flooding at [%ix%ix%i] l[%i] spread [%i] flooded [%i]",
                    current_light > spread_light ? "Skip" : "Run",
                    zox_sys_e_name,
                    update.pos.x,
                    update.pos.y,
                    update.pos.z,
                    current_light,
                    spread_light,
                    flooded);
            }
            if (current_light > spread_light) {
                spread_light = current_light;
            } else if (current_light < spread_light) {
                set_LightOctree(root_lnode, update.depth, update.pos, spread_light);
                dirty = 1;
            }
            if (flood_light(
                &lightlock->value,
                neighbor_locks,
                root_vnode,
                actives,
                root_lnode,
                neighbor_voxels,
                neighbor_actives,
                neighbor_lights,
                n_light_queues,
                update.depth,
                update.pos,
                spread_light,
                update.distance,
                darklight,
                light_air_decay,
                solidity,
                liquids,
                &flooded,
                update.channel))
            {
                dirty = 1;
            }
        }
        zox_sys_budget_end(light_flood);
        if (dirty) {
            light_node_dirty->value = zox_dirty_trigger;
        }
        zox_sys_increment();
    }
    __atomic_add_fetch(&light_flood_steps, flooded, __ATOMIC_RELAXED);
    zox_sys_on_end();
} zoxd_system(light_flood_system);
