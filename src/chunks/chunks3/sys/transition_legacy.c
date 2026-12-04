// Legacy per-material LOD transitions, retained as the non-atomic control and fallback.

// a neighbour's faces against this chunk still to build: a shown mesh's mesh, one held mid swap of its
//  own too (BuildDisabled builds once its chunk's relit, that never waits on a swap: two side by side don't lock)
static inline byte chunk_neighbors_rebuilding(ecs* world, entity chunk) {
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    for (byte n = 0; n < chunk_neighbors_length; n++) {
        const entity neighbor = neighbors->value[n];
        if (!zox_valid(neighbor) || !zox_has(neighbor, Chunk3)) {
            continue;
        }
        entity meshes[zox_chunk_meshes_max];
        const uint count = get_chunk_meshes(world, neighbor, meshes);
        for (uint i = 0; i < count; i++) {
            const entity mesh = meshes[i];
            if (!zox_has(mesh, Disabled) && (zox_has(mesh, BuildMesh) || zox_has(mesh, MeshDirty))) {
                return 1;
            }
        }
    }
    return 0;
}

// swaps a chunk's material to its mesh at the depth once that's ready: 1 when it's settled; a linked prepared revision
//  wins even at the active mesh's depth (a border revision), while chunk_mesh_at_depth remains the cached-lod lookup
static inline byte chunk_material_transition(ecs* world, entity chunk, entity material, byte depth, byte neighbors_busy) {
    const entity preparing = zox_get_link(world, material, PreparingMesh);
    const entity target = chunk_mesh_transition_target(world, material, depth);
    if (preparing != target && zox_valid(preparing)) {
        zox_unlink(world, material, PreparingMesh, preparing);
    }
    // nothing to show at this depth
    if (!target) {
        return 1;
    }
    if (zox_has(target, BuildDisabled)) {
        zox_remove(target, BuildDisabled);
        // merges after this frame, its ready check next frame
        if (preparing != target) {
            zox_link(world, material, PreparingMesh, target);
        }
        return 0;
    }
    // and its neighbours' faces against it built: a swap before showed holes where they hadn't caught up
    const byte ready = chunk_mesh_ready(world, chunk, target, chunk_lod_changing(world, chunk, depth)) && !neighbors_busy;
    if (!zox_has(target, Disabled)) {
        // shown already: once it's ready nothing else should be
        if (ready) {
            if (zox_valid(preparing)) {
                zox_unlink(world, material, PreparingMesh, preparing);
            }
            chunk_mesh_show(world, material, target);
        }
        return ready;
    }
    if (preparing != target) {
        zox_link(world, material, PreparingMesh, target);
    }
    // what's shown stops building while its chunk relights or generates (relit at their old depth they flickered
    //  dark), chunk_mesh_hold_system lets it build again after
    if (chunk_mesh_held(world, chunk)) {
        entity meshes[zox_chunk_meshes_max];
        const uint count = zox_get_children_by_id(world, material, meshes, zox_chunk_meshes_max, zox_id(ChunkMesh));
        for (uint i = 0; i < count; i++) {
            const entity mesh = meshes[i];
            if (mesh != target && !zox_has(mesh, Disabled) && !zox_has(mesh, BuildDisabled)) {
                zox_add(mesh, BuildDisabled);
            }
        }
    }
    if (!ready) {
        return 0;
    }
    zox_unlink(world, material, PreparingMesh, target);
    chunk_mesh_show(world, material, target);
    return 1;
}

static inline void chunk_mesh_transition_legacy(ecs* world, entity chunk, byte depth) {
    entity materials[zox_block_materials];
    const uint count = get_chunk_materials(world, chunk, materials);
    const byte neighbors_busy = chunk_neighbors_rebuilding(world, chunk);
    byte settled = 1;
    for (uint j = 0; j < count; j++) {
        settled &= chunk_material_transition(world, chunk, materials[j], depth, neighbors_busy);
    }
    if (settled) {
        zox_remove(chunk, ChunkLodDirty);
        zox_setv(chunk, ChunkTransitionQueued, 0);
        // settled: its neighbours' faces follow what it draws now (open into it while it swapped)
        chunk_neighbors_rebuild_sides(world, chunk);
    }
}
