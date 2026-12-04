// Heals the borders round a chunk whose shown meshes changed (ChunkShownChanged, chunk_mesh_show), a frame after,
//  once its ActiveDepth has merged: a neighbour's shown mesh built against another depth of it (MeshBuiltBorder) is
//  rebuilt against what it shows now (chunk_meshes_rebuild plans it so)
//  - a mesh built while this chunk showed nothing, or was mid swap, read it open and drew its whole border into it,
//    and a swap's group leaves out neighbours that show nothing yet: stable hidden faces (tst chunk_mesh_flicker,
//    about half its runs). The lod start's rebuild of every neighbour's every mesh (stream.c) used to heal some
//  - only meshes that read something else rebuild: group members were planned against its new depth already
//  - its materials at different depths (chunk_side_mixed) it waits a frame
void chunk_border_heal_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChunkNeighbors);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChunkNeighbors, neighbors);
        const byte depth = chunk_active_depth(world, e);
        if (depth == chunk_side_mixed) {
            continue;
        }
        zox_remove(e, ChunkShownChanged);
        for (byte d = 0; d < chunk_neighbors_length; d++) {
            const entity neighbor = neighbors->value[d];
            if (!zox_valid(neighbor) || !zox_has(neighbor, Chunk3)) {
                continue;
            }
            const byte facing = reverse_direction(d);
            byte stale = 0;
            entity materials[zox_block_materials];
            const uint count = get_chunk_materials(world, neighbor, materials);
            for (uint j = 0; j < count && !stale; j++) {
                const entity active = zox_get_link(world, materials[j], ActiveMesh);
                if (!zox_valid(active) || zox_has(active, Disabled) || !zox_has(active, MeshBuiltBorder)) {
                    continue;
                }
                stale = zox_get(active, MeshBuiltBorder)->value[facing] != depth;
            }
            if (stale) {
                chunk_meshes_rebuild(world, neighbor);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk_border_heal_system);
