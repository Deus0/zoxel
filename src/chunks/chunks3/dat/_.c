#include "mesh.c"
#include "terrain_place.c"

// a vox face corner's ambient occlusion (fun/ao27.c, ao6.c, and gpu_mesh.c's shader from these): it only darkens, an
//  open corner keeps its palette colour (as a block's textures bake it, so a vox of a block matches its terrain)
//  - no f suffix: they're written into the gpu mesher's glsl too
#define ao_no_neighbors 1.0
#define ao_small_darkness 0.8       // one voxel beside it
#define ao_edge_darkness 0.65       // two
#define ao_corner_darkness 0.5      // tucked in a corner
#define zox_ao_string(x) zox_ao_string_(x)
#define zox_ao_string_(x) #x


// Chunk States
#define zox_generate_terrain_start 1
#define zox_generate_terrain_landfill 1
#define zox_generate_terrain_vegetation 2
#define zox_generate_terrain_towns 3
#define zox_generate_terrain_sunlight 4
#define zox_generate_terrain_end2 5

byte zox_dbg_disable_chunk_mesh = 0;
byte zox_dbg_npc_all_max_depth = 0;
byte zox_split_textured_quads = 1;
byte zox_dbg_render_all_sides = 0;
byte zox_split_colored_chunks = 0;
byte zox_ambient_occlusion = 1;
#define zox_ambient_occlusion27

