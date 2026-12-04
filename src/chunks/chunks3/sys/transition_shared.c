extern byte zox_chunk_lighting_busy(ecs*, entity);
extern byte zox_chunk_mesh_lighting_busy(ecs*, entity);
extern byte zox_chunk_lights_settling(ecs*, entity);

// a chunk relighting or generating (its voxels, or again finer for a lod: ChunkLodDirty generate, generating): its
//  shown meshes hold (BuildDisabled), relit at their old depth they flickered dark, meshed from half made voxels they
//  showed what wasn't there
static inline byte chunk_mesh_held(ecs* world, entity chunk) {
    return zox_chunk_lighting_busy(world, chunk) || (zox_has(chunk, GenerateChunk) && zox_getv(chunk, GenerateChunk)) ||
        (zox_has(chunk, ChunkLodDirty) && zox_getv(chunk, ChunkLodDirty) == zox_chunk_lod_dirty_generating);
}

// built, on the gpu, lit and its colours on the gpu too (an unlit one drew dark for a frame), and for a lod's change
//  the lights round it settled too: a neighbour regenerating clears its lights, a mesh lit beside it read them dark at
//  its border, shown then lit (tst lod_light_flash), the old lod draws meanwhile; they never wait on this swap, so it
//  can't lock. A material new at the depth its chunk draws (an edit's: water placed, a block built) shows once built
//  and coloured as an edit's rebuild does: waiting on lights, flowing water relighting its chunk kept it hidden (tst
//  water_flow, ci)
static inline byte chunk_mesh_ready(ecs* world, entity chunk, entity mesh, byte lod_change) {
    return zox_has(mesh, MeshBuilt) &&
        !zox_has(mesh, BuildMesh) &&
        !zox_has(mesh, MeshDirty) &&
        !zox_has(mesh, MeshColorsDirty) &&
        (!zox_has(mesh, MeshFence) || !zox_getv(mesh, MeshFence)) &&
        !zox_chunk_mesh_lighting_busy(world, mesh) &&
        (!lod_change || (!zox_chunk_lighting_busy(world, chunk) && !zox_chunk_lights_settling(world, chunk)));
}

// a swap to a mesh at this depth changes what lod its chunk draws: a mesh of its at another depth is shown, or none of
//  its meshes are (it's new, or all hidden: it draws nothing yet)
static inline byte chunk_lod_changing(ecs* world, entity chunk, byte depth) {
    if (zox_has(chunk, ActiveDepth)) {
        return zox_getv(chunk, ActiveDepth) != depth;
    }
    entity materials[zox_block_materials];
    const uint count = get_chunk_materials(world, chunk, materials);
    byte shown = 0;
    for (uint j = 0; j < count; j++) {
        entity meshes[zox_chunk_meshes_max];
        const uint n = zox_get_children_by_id(world, materials[j], meshes, zox_chunk_meshes_max, zox_id(ChunkMesh));
        for (uint i = 0; i < n; i++) {
            if (zox_has(meshes[i], Disabled)) {
                continue;
            }
            if (zox_getv(meshes[i], RenderDepth) != depth) {
                return 1;
            }
            shown = 1;
        }
    }
    return !shown;
}

static inline uint chunk_draw_revision(ecs* world, entity chunk) {
    return zox_valid(chunk) && zox_has(chunk, ChunkDrawRevision) ? zox_getv(chunk, ChunkDrawRevision) : 0;
}

// shows only this mesh: enables it, disables its material's others, links it as the ActiveMesh. Border plans are
// preparation-only: ordinary active-mesh rebuilds must read the neighbours' current depths, not a stale commit plan.
static inline void chunk_mesh_show(ecs* world, entity material, entity target) {
    const entity active = zox_get_link(world, material, ActiveMesh);
    byte changed = active != target || zox_has(target, Disabled);
    if (active != target) {
        // ActiveMesh is exclusive. A single replacement also works across a deferred merge.
        zox_link(world, material, ActiveMesh, target);
    }
    if (zox_has(target, Disabled)) {
        zox_remove(target, Disabled);
    }
    if (zox_has(target, MeshBorderDepths)) {
        zox_remove(target, MeshBorderDepths);
    }
    if (zox_has(target, MeshBorderRevisions)) {
        zox_remove(target, MeshBorderRevisions);
    }
    entity meshes[zox_chunk_meshes_max];
    const uint count = zox_get_children_by_id(world, material, meshes, zox_chunk_meshes_max, zox_id(ChunkMesh));
    for (uint i = 0; i < count; i++) {
        if (meshes[i] != target && !zox_has(meshes[i], Disabled)) {
            changed = 1;
            zox_add(meshes[i], Disabled);
        }
    }
    if (changed) {
        const entity chunk = zox_get_parent(world, material);
        if (zox_valid(chunk)) {
#ifdef zox_tests
            zox_setv(target, TestMeshShownSettling, zox_chunk_lights_settling(world, chunk));
#endif
            zox_setv(chunk, ActiveDepth, zox_getv(target, RenderDepth));
            zox_setv(chunk, ChunkDrawRevision, chunk_draw_revision(world, chunk) + 1);
            if (!zox_has(chunk, ChunkShownChanged)) {
                zox_add(chunk, ChunkShownChanged);
            }
        }
    }
}

static inline entity chunk_mesh_transition_target(ecs* world, entity material, byte depth) {
    const entity preparing = zox_get_link(world, material, PreparingMesh);
    return zox_valid(preparing) && zox_getv(preparing, RenderDepth) == depth ? preparing :
        chunk_mesh_at_depth(world, material, depth);
}
