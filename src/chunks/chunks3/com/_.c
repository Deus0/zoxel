#ifdef zox_tests
zoxc_arrayd(TestMeshBorder, byte);
byte zox_test_capture_mesh_border = 0;
#endif
zox_tag(Chunk3);
zox_tag(ChunkMaterial);    // a chunk's child for one block material: its lod meshes (fun/materials.c)
zox_tag(NoiseChunk);
// a voxel drawn by an entity of its own (a cracked block's vox, vodes3): a chunk's child at its VoxelLocalPosition,
//  its voxel air in the chunk's mesh grids at full detail (fun/drawn.c), the chunk keeps it (collisions, light, saves)
zox_tag(VoxelDrawn);
zox_tag(VoxelsDrawn);      // a chunk with VoxelDrawn children (only those are looked through)
zox_tag(ColorChunk);
zox_tag(LinkChunk);
zox_tag(VoxelNodeDirty);
zox_tag(VoxelNodePostDirty);
zox_tag(ChunkUpdate);
zoxc_int3(ChunkPosition);
zoxc_int3(ChunkSize);
zoxc_byte(ChunkLodDirty);
zox_tag(BlocksSpawned);
// weak: where entities are, not who owns them, so unloading a chunk never deletes what walked into it
//  - npcs are owned by their spawn chunk (ChunkCharacters), the player by its game
zoxc_arrayd_with_remove(ChunkEntities, entity)
zox_tag(ChunkLink);        // links to the chunk an entity is in, which holds it in its ChunkEntities

// Removes an entity from its old chunks ChunkEntities, when moved, unlinked or destroyed
void on_unlink_ChunkLink(ecs* world, entity e, entity chunk) {
    if (!zox_valid(chunk) || !zox_has(chunk, ChunkEntities)) {
        return;
    }
    ChunkEntities* entities = zox_getm(chunk, ChunkEntities);
    remove_from_ChunkEntities(entities, e);
}
#define chunk_neighbors_length 6
zoxc_array(ChunkNeighbors, entity, chunk_neighbors_length);
zoxc_array(MeshBorderDepths, byte, chunk_neighbors_length);
zoxc_array(MeshBorderRevisions, uint, chunk_neighbors_length);
zoxc_uint(ChunkDrawRevision);
// the depths a chunk mesh's last build read its 6 neighbours at (chunk_voxel_grid, smooth_grid_drawn_depths): once a
//  neighbour shows another depth (ChunkShownChanged) the mesh is rebuilt if it read something else (sys/border_heal.c)
zoxc_array(MeshBuiltBorder, byte, chunk_neighbors_length);
zox_tag(ChunkShownChanged);     // a chunk's shown meshes changed this frame (chunk_mesh_show): its neighbours checked
#ifdef zox_tests
// what a mesh's last cpu build read of its 6 neighbours: their draw revisions, whether a plan (MeshBorderDepths) gave
//  them, the frame: tst seams logs them beside a stable hidden face; TestMeshShownSettling records its publication's
//  surrounding-light state for lod_light_flash
zoxc_array(TestMeshBuiltRevisions, uint, chunk_neighbors_length);
zoxc_uint(TestMeshBuiltFrame);
zoxc_byte(TestMeshBuiltPlanned);
zoxc_byte(TestMeshShownSettling);
#endif
#define chunk_side_open 255
#define chunk_side_mixed 254
zoxc_byte(ActiveDepth);
typedef struct {
    entity chunk;
    double score;
} ChunkTransitionUpdate;
zoxc_arrayd(ChunkTransitionQueue, ChunkTransitionUpdate);
zoxc_double(ChunkTransitionQueued);
zoxc_entity(MeshGroupOwner);
zoxc_float(RaycastRange);
#include "voxels.c"
#include "bones.c"
#include "queue.c"
#include "damage.c"
// Voxes
zox_tag(Vox);
zox_tag(VoxLods);       // a single max detail vox, that has a child VoxLodMesh per depth
zox_tag(VoxLodMesh);    // a mesh built from its parent VoxLods at its RenderDepth
// zoxc_byte(ChunkLod);    // we using this??!?!
zoxc_hashmap(ChunkLinks, int3)
// operations
zoxc_byte(CloneVox);
zox_tag(CloneVoxLink);
zox_tag(VoxLink);          // links to a child vox that holds voxel data, i.e. a characters vox
zox_tag(VoxOwner);         // has a child vox, linked with VoxLink
zox_tag(CombineVox);
zoxc_entitiesw(CombineList);
zoxc_arrayd(CombinePositions, byte3);
zoxc_arrayd(CombineDepths, byte);   // depth to sample each CombineList vox at
// a colored model's material id a palette entry (ColorRGBs' index), as MagicaVoxel's: zox_block_material_* (solid,
//  liquid: see through); only on a model with more than solid (none: all solid, vox_material_table)
zoxc_arrayd(MaterialIDs, byte);
// blocks' own data in their chunk, for the few that have it (a bed's direction, a filler's offset), fun/block_data.c:
//  entries packed in one buffer, each its position (3 bytes), length (1) and data (length bytes)
zoxc_arrayd(BlockDatas, byte);
// blocks switched on in their chunk (a door open, a gravity cube on), a byte a voxel, 0 off (fun/active.c): saved with
//  it; later a wire's power level. Nothing on: one node, 0
typedef struct {
    void* ptr;
    byte value;
} ActiveOctree;
zoxc_octree_basic(ActiveOctree, byte, 0);
create_octree_setters(ActiveOctree);
create_octree_accessors(ActiveOctree);
create_octree_reducer(ActiveOctree);

// ChunkLodDirty
// - chunk_lod_system
// - chunk_mesh_spawn2_system
// - chunk_mesh_transition_system
#define zox_chunk_lod_dirty_start 1
#define zox_chunk_lod_dirty_generate 1
#define zox_chunk_lod_dirty_generating 2
#define zox_chunk_lod_dirty_spawn 3
#define zox_chunk_lod_dirty_toggle 4
#define zox_chunk_lod_dirty_end 0

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingGpuMeshing);
zox_tag(SettingGreedyMeshing);

void zox_components_chunks3(ecs* world) {
    zoxd_tag(SettingGpuMeshing);
    zoxd_tag(SettingGreedyMeshing);

    // zoxd_nf_tag
    // Types
#ifdef zox_tests
    zoxd_arrayd(TestMeshBorder);
#endif
    zoxd_tag(Chunk3);
    zoxd_tag(ChunkMaterial);
    zoxd_tag(ColorChunk);
    zoxd_tag(LinkChunk);
    zoxd_tag(NoiseChunk);
    zoxd_tag(VoxelDrawn);
    zoxd_tag(VoxelsDrawn);
    zoxd_tag(Vox);
    zoxd_tag(VoxLods);
    zoxd_tag(VoxLodMesh);
    // Events
    zoxd_tag(VoxelNodeDirty);
    zoxd_tag(VoxelNodePostDirty);
    zoxd_tag(ChunkUpdate);
    // Data
    zoxd_byte(ChunkLodDirty);
    zoxd_tag(BlocksSpawned);
    zoxd_int3(ChunkPosition);
    zoxd_int3(ChunkSize);
    // Links
    zoxd(ChunkNeighbors);
    zoxd(MeshBorderDepths);
    zoxd(MeshBorderRevisions);
    zoxd_uint(ChunkDrawRevision);
    zoxd(MeshBuiltBorder);
    zoxd_tag(ChunkShownChanged);
#ifdef zox_tests
    zoxd(TestMeshBuiltRevisions);
    zoxd_uint(TestMeshBuiltFrame);
    zoxd_byte(TestMeshBuiltPlanned);
    zoxd_byte(TestMeshShownSettling);
#endif
    zoxd_byte(ActiveDepth);
    zoxd_arrayd(ChunkTransitionQueue);
    zoxd_double(ChunkTransitionQueued);
    zoxd_entity(MeshGroupOwner);
    // Pointers
    zoxd_octree(VoxelNode);
    zoxd(VoxelNodeLock);
    zoxd_octree(BoneNode);
    zoxd_arrayd(CombineOver);
    zoxd_arrayd(CombineBones);
    zoxd_arrayd(CombineParents);
    zoxd_int3(FleshSize);
    zoxd_entitiesw(ChunkEntities);
    zoxd_nf_link(ChunkLink);
    zox_on_unlink(on_unlink_ChunkLink, ChunkLink);
    zoxd_queue(VoxelNodeQueue);
    // Voxes
    // zoxd_byte(ChunkLod);
    zoxd_hashmap(ChunkLinks);
    // operations
    zoxd_byte(CloneVox);
    zoxd_tag_event(CombineVox);
    zoxd_nf_link(CloneVoxLink);
    zoxd_nf_link(VoxLink);
    zoxd_tag(VoxOwner);
    zoxd_entitiesw(CombineList);
    zoxd_arrayd(CombinePositions);
    zoxd_arrayd(CombineDepths);
    zoxd_arrayd(MaterialIDs);
    zoxd_arrayd(BlockDatas);
    zoxd_octree(ActiveOctree);
}
