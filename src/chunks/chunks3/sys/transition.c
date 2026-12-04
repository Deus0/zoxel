byte zox_chunks3_atomic_transitions = 1;

#ifdef zox_tests
struct {
    uint roots;
    uint plan_matches;
    uint prepares;
    uint ready_checks;
    uint ready_materials;
    uint ready_waits;
    uint commits;
} zox_tst_transition_stats;
#endif

// The depth of the enabled meshes, not RenderDepth's pending target. Open with nothing shown; mixed means a caller
// must wait for one chunk-wide active depth before using it as a neighbour border.
static inline byte chunk_active_depth(ecs* world, entity chunk) {
    if (zox_valid(chunk) && zox_has(chunk, ActiveDepth)) {
        return zox_getv(chunk, ActiveDepth);
    }
    byte drawn = chunk_side_open;
    entity materials[zox_block_materials];
    const uint count = get_chunk_materials(world, chunk, materials);
    for (uint j = 0; j < count; j++) {
        const entity active = zox_get_link(world, materials[j], ActiveMesh);
        if (zox_valid(active) && !zox_has(active, Disabled)) {
            const byte depth = zox_getv(active, RenderDepth);
            if (drawn != chunk_side_open && drawn != depth) {
                return chunk_side_mixed;
            }
            drawn = depth;
        }
    }
    return drawn;
}

// A prepared mesh's six border inputs. Group members use the depths they will commit together; an outside chunk keeps
// its active depth even if its own RenderDepth is pending. Unfinished voxels remain open. No global preparing heuristic.
static inline byte chunk_mesh_plan_values(ecs* world, entity chunk, const entity* group_chunks,
    const byte* group_depths, byte group_count, MeshBorderDepths* planned, MeshBorderRevisions* revisions)
{
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    for (byte d = 0; d < 6; d++) {
        const entity neighbor = neighbors->value[d];
        revisions->value[d] = chunk_draw_revision(world, neighbor);
        byte depth = chunk_side_open;
        if (zox_valid(neighbor)) {
            const byte generating = (zox_has(neighbor, GenerateChunk) && zox_getv(neighbor, GenerateChunk)) ||
                (zox_has(neighbor, ChunkLodDirty) && zox_getv(neighbor, ChunkLodDirty) != zox_chunk_lod_dirty_toggle);
            depth = chunk_active_depth(world, neighbor);
            if (depth == chunk_side_mixed) {
                return 0;
            }
            if (!generating) {
                for (byte i = 0; i < group_count; i++) {
                    if (group_chunks[i] == neighbor) {
                        depth = group_depths[i];
                        break;
                    }
                }
            }
        }
        planned->value[d] = depth;
    }
    return 1;
}

static inline byte chunk_mesh_plan(ecs* world, entity chunk, entity mesh, const entity* group_chunks,
    const byte* group_depths, byte group_count)
{
    MeshBorderDepths planned;
    MeshBorderRevisions revisions;
    if (!chunk_mesh_plan_values(world, chunk, group_chunks, group_depths, group_count, &planned, &revisions)) {
        return 0;
    }
    zox_set_data(mesh, MeshBorderDepths, planned);
    zox_set_data(mesh, MeshBorderRevisions, revisions);
    return 1;
}

static inline byte chunk_mesh_plan_matches(ecs* world, entity chunk, entity mesh, const entity* group_chunks,
    const byte* group_depths, byte group_count)
{
#ifdef zox_tests
    zox_tst_transition_stats.plan_matches++;
#endif
    if (!zox_valid(mesh) || !zox_has(mesh, MeshBorderDepths) || !zox_has(mesh, MeshBorderRevisions)) {
        return 0;
    }
    MeshBorderDepths planned;
    MeshBorderRevisions revisions;
    if (!chunk_mesh_plan_values(world, chunk, group_chunks, group_depths, group_count, &planned, &revisions)) {
        return 0;
    }
    const MeshBorderDepths* old_depths = zox_get(mesh, MeshBorderDepths);
    const MeshBorderRevisions* old_revisions = zox_get(mesh, MeshBorderRevisions);
    for (byte d = 0; d < 6; d++) {
        if (planned.value[d] != old_depths->value[d] || revisions.value[d] != old_revisions->value[d]) {
            return 0;
        }
    }
    return 1;
}

static inline byte chunk_mesh_plan_valid(ecs* world, entity chunk, entity mesh) {
    if (!zox_valid(mesh) || !zox_has(mesh, MeshBorderRevisions)) {
        return 1;
    }
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    const MeshBorderRevisions* revisions = zox_get(mesh, MeshBorderRevisions);
    for (byte d = 0; d < 6; d++) {
        if (revisions->value[d] != chunk_draw_revision(world, neighbors->value[d])) {
            return 0;
        }
    }
    return 1;
}

static inline byte chunk_border_lod_invariant(ecs* world, entity chunk, byte direction, byte old_depth, byte new_depth) {
    if (old_depth == new_depth) {
        return 1;
    }
    if (old_depth >= chunk_side_mixed || new_depth >= chunk_side_mixed || !zox_has(chunk, VoxelNode)) {
        return 0;
    }
    const byte axis = direction / 2, positive = direction & 1, a = axis == 0 ? 1 : 0, b = axis == 2 ? 1 : 2;
    const byte fine = old_depth > new_depth ? old_depth : new_depth;
    const byte coarse = old_depth < new_depth ? old_depth : new_depth;
    const int shift = fine - coarse;
    const int size = octree_size(fine);
    spinlock* lock = &(zox_mut(chunk, VoxelNodeLock)->value);
    spin_lock(lock);
    const VoxelNode* voxels = zox_get(chunk, VoxelNode);
    byte same = 1;
    for (int u = 0; u < size && same; u++) for (int v = 0; v < size; v++) {
        byte cell[3];
        cell[axis] = positive ? size - 1 : 0;
        cell[a] = u;
        cell[b] = v;
        const byte3 at = { cell[0], cell[1], cell[2] };
        const byte3 parent = { at.x >> shift, at.y >> shift, at.z >> shift };
        if (getv_VoxelNode(voxels, fine, at) != getv_VoxelNode(voxels, coarse, parent))
        {
            same = 0;
            break;
        }
    }
    spin_unlock(lock);
    return same;
}

// Readiness is group-wide: no centre or same-lod neighbour revision shows until every changed mesh can show. Changed
// targets need an explicit plan; active meshes already at their group's depth need no replacement.
static inline byte chunk_mesh_group_collect(ecs* world, entity root, entity* chunks, byte* depths, byte* count,
    entity* initiators, byte* initiator_count, byte capacity)
{
    *count = *initiator_count = 0;
    if (!capacity || !zox_has(root, NodeDepth) || !zox_has(root, ChunkNeighbors)) return 0;
    chunks[(*count)++] = root;
    depths[0] = chunk_drawn_depth(world, root);
    const byte previous = chunk_active_depth(world, root);
    initiators[(*initiator_count)++] = root;
    const ChunkNeighbors* neighbors = zox_get(root, ChunkNeighbors);
    for (byte d = 0; d < 6; d++) {
        const entity neighbor = neighbors->value[d];
        if (!zox_valid(neighbor) || !zox_has(neighbor, Chunk3)) continue;
        if (zox_has(neighbor, ChunkLodDirty) && zox_getv(neighbor, ChunkLodDirty) == zox_chunk_lod_dirty_toggle) {
            if (*initiator_count >= capacity) return 0;
            initiators[(*initiator_count)++] = neighbor;
        }
        if (previous != chunk_side_open && chunk_border_lod_invariant(world, root, d, previous, depths[0])) {
            continue;
        }
        const byte active = chunk_active_depth(world, neighbor);
        if (active == chunk_side_open) continue;
        if (active == chunk_side_mixed || *count >= capacity) return 0;
        // Only the root changes LOD. Direct neighbours replace their touching borders at their current depth.
        depths[*count] = active;
        chunks[(*count)++] = neighbor;
    }
    return 1;
}

// Spread ownership across the terrain. The six face neighbours have six different priorities,
// so a row of consecutively spawned chunks does not have to settle in entity-id order.
static inline int chunk_transition_priority(ecs* world, entity chunk) {
    if (!zox_has(chunk, ChunkPosition)) return 0;
    const int3 p = zox_getv(chunk, ChunkPosition);
    const int priority = (p.x % 7 + 2 * (p.y % 7) + 3 * (p.z % 7)) % 7;
    return priority < 0 ? priority + 7 : priority;
}

static inline byte chunk_transition_precedes_priority(entity a, int pa, entity b, int pb) {
    return pa == pb ? a < b : pa < pb;
}

static inline byte chunk_transition_precedes(ecs* world, entity a, entity b) {
    return chunk_transition_precedes_priority(a, chunk_transition_priority(world, a), b, chunk_transition_priority(world, b));
}

static inline entity chunk_mesh_group_owner(ecs* world, const entity* initiators, byte count) {
    entity lod_owner = 0, border_owner = 0;
    for (byte i = 0; i < count; i++) {
        const entity candidate = initiators[i];
        if (zox_has(candidate, ChunkLodDirty) && zox_getv(candidate, ChunkLodDirty) == zox_chunk_lod_dirty_toggle) {
            if (!lod_owner || chunk_transition_precedes(world, candidate, lod_owner)) {
                lod_owner = candidate;
            }
        } else if (!border_owner || chunk_transition_precedes(world, candidate, border_owner)) {
            border_owner = candidate;
        }
    }
    return lod_owner ? lod_owner : border_owner;
}

static inline byte chunk_transition_owns(ecs* world, entity root) {
    if (!zox_has(root, ChunkNeighbors)) {
        return 0;
    }
    entity owner = root;
    int owner_priority = chunk_transition_priority(world, root);
    const ChunkNeighbors* neighbors = zox_get(root, ChunkNeighbors);
    for (byte d = 0; d < 6; d++) {
        const entity neighbor = neighbors->value[d];
        if (!zox_valid(neighbor) || !zox_has(neighbor, ChunkLodDirty) ||
            zox_getv(neighbor, ChunkLodDirty) != zox_chunk_lod_dirty_toggle)
        {
            continue;
        }
        const int priority = chunk_transition_priority(world, neighbor);
        if (chunk_transition_precedes_priority(neighbor, priority, owner, owner_priority)) {
            owner = neighbor;
            owner_priority = priority;
        }
    }
    return owner == root;
}

static inline entity chunk_mesh_spawn_revision(ecs* world, entity chunk, entity material, byte depth) {
    const entity active = zox_get_link(world, material, ActiveMesh);
    if (!zox_valid(active) && (!zox_has(chunk, TransformMatrix) || !zox_has(chunk, RenderDisabled))) {
        return 0;
    }
    const float4x4 matrix = zox_valid(active) ? zox_getv(active, TransformMatrix) : zox_getv(chunk, TransformMatrix);
    const byte render_disabled = zox_valid(active) ? zox_getv(active, RenderDisabled) : zox_getv(chunk, RenderDisabled);
    const entity tilemap = zox_valid(active) ? zox_get_link(world, active, MaterialLink) : zox_get_link(world, chunk, Tilemap);
    return spawn_chunk_mesh_textured(world, material, matrix, depth, render_disabled, tilemap, zox_getv(material, BlockMaterial));
}

// Prepare a hidden target, reusing an inactive mesh at this depth (same-lod border revisions ping-pong two meshes).
// Only the target gets the plan and BuildMesh; the active mesh keeps drawing its old geometry until group commit.
static inline entity chunk_mesh_prepare(ecs* world, entity chunk, entity material, byte depth, const entity* group_chunks,
    const byte* group_depths, byte group_count)
{
#ifdef zox_tests
    zox_tst_transition_stats.prepares++;
#endif
    const entity active = zox_get_link(world, material, ActiveMesh);
    entity target = zox_get_link(world, material, PreparingMesh);
    if (!zox_valid(target) || zox_getv(target, RenderDepth) != depth || target == active) {
        target = 0;
    }
    if (!target && zox_valid(active) && zox_getv(active, RenderDepth) == depth) {
        entity meshes[zox_chunk_meshes_max];
        const uint count = zox_get_children_by_id(world, material, meshes, zox_chunk_meshes_max, zox_id(ChunkMesh));
        for (uint i = 0; i < count; i++) {
            if (meshes[i] != active && zox_has(meshes[i], Disabled) && zox_getv(meshes[i], RenderDepth) == depth) {
                target = meshes[i];
                break;
            }
        }
    } else if (!target) {
        target = chunk_mesh_at_depth(world, material, depth);
    }
    if (!target) {
        target = chunk_mesh_spawn_revision(world, chunk, material, depth);
    }
    if (!target) {
        return 0;
    }
    if (!chunk_mesh_plan(world, chunk, target, group_chunks, group_depths, group_count)) {
        return 0;
    }
    const entity preparing = zox_get_link(world, material, PreparingMesh);
    zox_setv(target, MeshGroupOwner, group_count ? group_chunks[0] : 0);
    if (preparing != target) {
        zox_link(world, material, PreparingMesh, target);
    }
    if (zox_has(target, BuildDisabled)) {
        zox_remove(target, BuildDisabled);
    }
    zox_add(target, BuildMesh);
    return target;
}

static inline byte chunk_mesh_group_ready(ecs* world, const entity* chunks, const byte* depths, byte count) {
#ifdef zox_tests
    zox_tst_transition_stats.ready_checks++;
#endif
    for (byte i = 0; i < count; i++) {
        const entity chunk = chunks[i];
        if (!zox_valid(chunk) || chunk_active_depth(world, chunk) == chunk_side_mixed ||
            (zox_has(chunk, GenerateChunk) && zox_getv(chunk, GenerateChunk)) ||
            (zox_has(chunk, ChunkLodDirty) && zox_getv(chunk, ChunkLodDirty) != zox_chunk_lod_dirty_toggle))
        {
            return 0;
        }
        entity materials[zox_block_materials];
        const uint material_count = get_chunk_materials(world, chunk, materials);
        const byte lod_change = chunk_lod_changing(world, chunk, depths[i]);
        for (uint j = 0; j < material_count; j++) {
#ifdef zox_tests
            zox_tst_transition_stats.ready_materials++;
#endif
            const entity material = materials[j];
            const entity target = chunk_mesh_transition_target(world, material, depths[i]);
            if (!target) {
                continue;
            }
            const entity active = zox_get_link(world, material, ActiveMesh);
            if (target != active && !zox_has(target, MeshBorderDepths)) {
                return 0;
            }
            if (target != active && zox_has(target, MeshGroupOwner) && zox_getv(target, MeshGroupOwner) &&
                zox_getv(target, MeshGroupOwner) != chunks[0])
            {
                return 0;
            }
            if (zox_has(target, BuildDisabled) || !chunk_mesh_plan_valid(world, chunk, target) ||
                !chunk_mesh_ready(world, chunk, target, lod_change))
            {
                return 0;
            }
        }
    }
    return 1;
}

static inline byte chunk_mesh_group_commit(ecs* world, const entity* chunks, const byte* depths, byte count) {
    if (!chunk_mesh_group_ready(world, chunks, depths, count)) {
#ifdef zox_tests
        zox_tst_transition_stats.ready_waits++;
#endif
        return 0;
    }
    for (byte i = 0; i < count; i++) {
        entity materials[zox_block_materials];
        const uint material_count = get_chunk_materials(world, chunks[i], materials);
        for (uint j = 0; j < material_count; j++) {
            const entity material = materials[j];
            const entity target = chunk_mesh_transition_target(world, material, depths[i]);
            if (!target) {
                continue;
            }
            const entity preparing = zox_get_link(world, material, PreparingMesh);
            if (zox_valid(preparing)) {
                zox_unlink(world, material, PreparingMesh, preparing);
            }
            if (zox_has(target, MeshGroupOwner)) {
                zox_setv(target, MeshGroupOwner, 0);
            }
            chunk_mesh_show(world, material, target);
        }
    }
#ifdef zox_tests
    zox_tst_transition_stats.commits++;
#endif
    return 1;
}

#define chunk_transition_group_max 7

static inline void chunk_mesh_transition_group(ecs* world, entity root) {
#ifdef zox_tests
    zox_tst_transition_stats.roots++;
#endif
    entity chunks[chunk_transition_group_max], initiators[chunk_transition_group_max];
    byte depths[chunk_transition_group_max], count = 0, initiator_count = 0;
    const byte collected = chunk_mesh_group_collect(world, root, chunks, depths, &count, initiators, &initiator_count,
        chunk_transition_group_max);
    if (!collected) {
        return;
    }
    byte prepared = 0, waiting = 0;
    for (byte i = 0; i < count; i++) {
        entity materials[zox_block_materials];
        const uint material_count = get_chunk_materials(world, chunks[i], materials);
        for (uint j = 0; j < material_count; j++) {
            const entity material = materials[j];
            const entity preparing = zox_get_link(world, material, PreparingMesh);
            if (zox_valid(preparing) && zox_has(preparing, MeshBorderDepths)) {
                const entity owner = zox_has(preparing, MeshGroupOwner) ? zox_getv(preparing, MeshGroupOwner) : 0;
                if (owner && owner != root && zox_valid(owner) && chunk_transition_precedes(world, owner, root) && zox_has(owner, ChunkLodDirty) &&
                    zox_getv(owner, ChunkLodDirty) == zox_chunk_lod_dirty_toggle)
                {
                    return;
                }
            }
            const byte preparing_at_depth = zox_valid(preparing) && zox_getv(preparing, RenderDepth) == depths[i];
            if (preparing_at_depth &&
                (zox_has(preparing, BuildDisabled) || !zox_has(preparing, MeshBuilt) || zox_has(preparing, BuildMesh) ||
                zox_has(preparing, MeshDirty) || zox_has(preparing, MeshColorsDirty)))
            {
                waiting = 1;
                continue;
            }
            const byte matches = preparing_at_depth &&
                chunk_mesh_plan_matches(world, chunks[i], preparing, chunks, depths, count);
            if (preparing_at_depth && !zox_has(preparing, BuildDisabled) && matches)
            {
                if (!zox_has(preparing, MeshGroupOwner) || zox_getv(preparing, MeshGroupOwner) != root) {
                    zox_setv(preparing, MeshGroupOwner, root);
                    prepared = 1;
                }
                continue;
            }
            if (!chunk_mesh_prepare(world, chunks[i], material, depths[i], chunks, depths, count)) {
                return;
            }
            prepared = 1;
        }
    }
    if (prepared || waiting) {
        return;
    }
    if (!chunk_mesh_group_commit(world, chunks, depths, count)) {
        return;
    }
    zox_remove(root, ChunkLodDirty);
    zox_setv(root, ChunkTransitionQueued, 0);
}

// swaps a chunk's materials to their meshes at its RenderDepth once they're ready, what they show drawing until then
//  (doc/done/streaming.md), each material on its own
//  - what's shown is what isn't Disabled (the renderer's truth): the ActiveMesh link lagged (chunk_mesh_spawn_system
//    enables meshes it spawns), and hiding a mesh shown but not linked was a hole
//  - the target is found from the depth every frame: a depth changing back mid swap (3 to 2 to 3) swapped to a stale one
//  - shown already: it stays, the others go once it's ready; hidden: it builds hidden (BuildDisabled off), the shown ones
//    stop building while the chunk relights (relit at their old depth they flickered dark), then it swaps in one step
//    once chunk_mesh_ready
//  - swaps once its neighbours' faces against it are built (chunk_neighbors_rebuilding): open into it while it's
//    unsettled (chunk_side_depth), rebuilt against what it draws once it's settled
//  - was: a step a frame and two 0.1s timers restarting while busy (fudges over the flicker, tst lod_swap catches it)
void chunk_mesh_transition_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_budget(chunk_mesh_transition, 2.0);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChunkTransitionQueue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ChunkTransitionQueue, queue);
        for (int j = 0; j < queue->length; j++) {
            const entity chunk = queue->value[j].chunk;
            if (zox_sys_budget_spent(chunk_mesh_transition)) {
                break;
            }
            if (!zox_valid(chunk) || !zox_has(chunk, ChunkLodDirty) ||
                zox_getv(chunk, ChunkLodDirty) != zox_chunk_lod_dirty_toggle)
            {
                continue;
            }
            zox_sys_budget_start(chunk_mesh_transition);
            const byte depth = zox_getv(chunk, RenderDepth);
            if (zox_chunks3_atomic_transitions) {
                chunk_mesh_transition_group(world, chunk);
            } else {
                chunk_mesh_transition_legacy(world, chunk, depth);
            }
            zox_sys_budget_end(chunk_mesh_transition);
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk_mesh_transition_system);

// NOTE: Lets a shown chunk mesh held (BuildDisabled: a lod swap stopped it building) build again once its chunk has
//  relit and generated: a neighbour's lod or voxels changed its faces, held stale beside them it was a hole for as
//  long as its swap took (tst chunk_mesh_flicker); its own system, as the swap skips chunks while their sides build
void chunk_mesh_hold_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity material = zox_get_parent(world, e);
        const entity chunk = zox_valid(material) ? zox_get_parent(world, material) : 0;
        if (zox_valid(chunk) && !chunk_mesh_held(world, chunk)) {
            zox_remove(e, BuildDisabled);
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk_mesh_hold_system);
