/*
 * +------------------------------------------------------+
 * | Zox Module: Chunks3                                  |
 * |                                                      |
 * |  Generation - Octrees - Meshing - Spatial - Chunk    |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - core voxel code
 *      - octree node, goes down n levels
 *      - can be rendered as cubes and optimized triangles
 *
 * */
#include "set/_.c"
#include "com/_.c"
#include "dat/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#include "io/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif
#ifndef zox_disable_net
    #include "net/_.c"
#endif

void import_chunks3(ecs* world) {
    zox_module(chunks3);
    // the children on each side of a node, which faces hide reads (get_node_sides_all_hide: colored meshes, borders):
    //  filled once here (the sides system filled it each run, before SidesOctree went)
    init_side_child_indices();
    zox_components_chunks3(world);
    zox_systems_chunks3(world);
    zox_systems_chunksio(world);
    zox_systems_chunks3_debug(world);
    add_hook_spawn_prefabs(spawn_prefabs_chunks);
    add_hook_spawn_prefabs(chunks3_settings_events);
    add_hook_gpu_dispose(gpu_dispose_vox_gpu);
    add_hook_gpu_restore(gpu_restore_vox_gpu);      // after rendering's (its MeshDirty taken off gpu meshes)
#ifdef zox_tests
    add_hook_files_load(zox_tests_chunks3);
    zox_tsts_chunks3_positions();
    zox_tsts_chunks3_io();
    zox_tsts_chunks3_sides();
    zox_tsts_chunks3_vox_mesh_grid();
    zox_tsts_chunks3_perf_meshing();
    zox_tsts_chunks3_vox_materials();
    zox_tsts_icon_bake(world);
    zox_tsts_chunks3_gpu_mesh();
    zox_tsts_chunks3_gpu_vox_colors();
    zox_tsts_chunks3_debug_octree();
#endif
#ifndef zox_disable_net
    zox_add_module(chunks3net);
#endif
}


// TODO: f2 + f3 = see sometimes  random quads at bottom of chunks, weird asf - now its just occasional mostly fixed
// TODO: Check per split quad if voxel exists
// TODO: Fetch all Block Managers found, not just single
// TODO: Build up adjacent faces in another system

/*
 *  Chunks3 Colored
 *
 *      - Specifically for our game models
 *      - Npcs
 *      - Grass
 *      - Clouds
 *      - Even Textured Blocks, they get baked down
 *
 * */
// TODO: Use Sides Data for building
// TODO: Proper AO using all cube neighbors

// todo: make basic building 12x6x6, spawn randomly in chunks
// todo: remember dont spawn chunk if surrounding chunk hasn't spawn their structures yet
//          - since structures will update voxels accross chunks
// todo: debug system will render bounds of structures around map (based on LODs)
// todo: spawn tree structures out of grass voxels, the structure bounding boxes exist to limit their growths

