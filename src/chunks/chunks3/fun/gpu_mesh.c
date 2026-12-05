// GPU meshing, proof of concept (doc/plans/gpu_meshing.md): a voxel octree to a mesh in a compute shader
//  - the chunk's voxels at the meshed depth as a grid of bytes with a voxel of border from its 26 neighbours
//      (smooth lighting's grid, lights3/fun/smooth_grid.c) are uploaded, one invocation per voxel reads it
//  - a face into a neighbour chunk shows when its voxel there is air, into a missing chunk as edge_faces says
//  - each drawn voxel's face next to air (or the chunk's edge, no neighbours yet) claims a slot by adding 6 to the
//      index count of an indirect draw command, and writes its 4 vertices and 6 indices, unordered
//  - every face is counted (faces_wanted, its own buffer: one the draws read stalls a read back), only the first max_faces are written and drawn:
//      a mesher sized by a guess grows when the count comes back over it (gpu_mesher_counted, gpu_mesher_grow) and
//      meshes again; 3 a voxel can't overflow (a chunk's most faces are its checkers, half its voxels showing all 6)
//  - vertices are vec4: xyz the corner in voxels at the meshed depth, w packs (gpu_mesh_vertex_*):
//      voxel (bits 0-7), direction (8-10), the corner's light (11-18), the corner's side of the face (19-20,
//      bit 19 its +a side, bit 20 its +b side, a and b the face's axes as smooth_face_axes)
//  - lit: the lights grid too (an open node its leaves' max), each corner's light by smooth lighting's rule
//      (smooth_face_lights): the face's, two edges' and the corner's lights averaged, a corner behind two solid
//      edges is darklight, in a chunk without lights sunlight above and darklight elsewhere
//  - each vertex also gets its face's 4 corner lights in one uint (byte s = corner side s), so a fragment can blend
//      them across the face (gpu_mesh_light_pixel) instead of across its two triangles
//  - the vertex, light and index buffers are plain gl buffers, the command an indirect draw's: gpu_mesher_draw draws
//      the mesh with no copy back to the cpu (tst gpu_mesh_views, gpu_light_views)
//  - meshing at a lower depth than the octree's is a lod: the grid is filled at that depth (a node's value)
//  - lower blocks (flowing water): heights, 4 bits a block in eighths (0 full, gpu_mesher_set_heights), its top and
//      its sides' tops at its height when its top shows (as chunks3 build_textured.c)
//  - a chunk material's mesh (gpu_mesher_set_material): only its block material's voxels, faces hidden as cpu sides
//      hide them (block_material_hides), by two 256 bit masks
//  - textured (gpu_mesher_set_uvs): each vertex its tilemap uv, the cpu's for that block, direction and corner;
//    liquids instead take the cpu's whole-texture uv (gpu_mesher_set_whole_texture)
//  - colored (gpu_mesher_set_colors, vox models): each vertex its palette colour darkened by ambient occlusion as the
//      cpu's (fun/ao27.c): the face's two edge voxels and its corner voxel past it, see through voxels don't darken
//  - no merging of faces yet
//  - needs compute (OpenGL ES 3.1+, OpenGL 4.3+): gpu_mesher_create returns 0 without it, cpu meshing stays

typedef struct {
    uint program;
    uint voxels;        // the voxels grid, 4 bytes a uint (binding 0)
    uint command;       // DrawElementsIndirectCommand, its index count 6 a face (binding 1)
    uint count;         // the faces the mesh wanted, read back (binding 8), never drawn from
    uint vertices;      // 4 vec4 a face (binding 2)
    uint indices;       // 6 uints a face (binding 3)
    uint lights;        // the lights grid (binding 4)
    uint vertex_lights; // a uint a vertex: its face's 4 corner lights (binding 5); light_stride 2: two, the sky's then
                        //  blocks' (terrain's)
    byte light_stride;  // uints a vertex in vertex_lights, 0 or 1 one
    byte blocks;        // the lights grid has blocks' light after the sky's (smooth_grid's block), its cells again
    uint uvs;           // the tilemap's uvs, 24 a block: its 6 directions' 4 corners as the cpu's (binding 6), not its own
    uint vertex_uvs;    // a vec2 a vertex, written when uvs are given (binding 7)
    uint vertex_colors; // a uint a vertex, rgb a byte each, written when colored (binding 9)
    byte colored;       // palette given (gpu_mesher_set_colors)
    uint palette[256];  // voxel v's colour, rgb a byte each
    byte ambient;       // ambient occlusion (zox_ambient_occlusion), else each direction a shade (add_voxel_face_colors)
    uint occludes[8];   // voxels that darken corners, bit v - 1 (solid ones)
    byte sided;         // a model's lod: the lights grid holds each cell's sides that hide (bit d: its side facing d
                        //  all hides at full detail, get_node_sides_all_hide), a face hides by its neighbour's side
    byte skinned;       // a sided model's bones too: the lights grid's second half each cell's bone (255 air), each
                        //  vertex's two bones and weight into vertex_lights, as the cpu's (bones/sys/generate.c)
    uint bones_count;
    uint parents[64];   // each bone's parent's index, a byte each (255 none)
    byte greedy;        // a colored mesh's faces merged (fun/greedy.c's rule and order): its faces' keys, each row's runs,
                        //  then quads, three dispatches; its count read back after
    uint scratch;       // greedy: each face's key, bones and run (binding 10)
    size_t scratch_bytes;
    float4 place;       // colored: its vertices at xyz + voxel * w (a model's space), not lit (no face lights)
    byte textured;      // uvs given (gpu_mesher_set_uvs)
    byte whole_texture; // a liquid: each face spans its own texture, not a tilemap tile
    uint max_faces;     // room in the vertex, light and index buffers
    ulong fence;        // after the last mesh, 0 once its count was read (gpu_mesher_counted)
    byte edge_faces;    // faces into a missing chunk, 1: drawn, 0: culled except the top (as cpu sides do with no
                        //  neighbour chunk, build_voxel_sides), 1 by default
    uint vao;           // drawing the vertices and indices, made on the first draw
    uint heights[32];   // a block's height in eighths, 4 bits a block (voxel v at bits (v - 1) * 4), 0 full
    uint drawn[8];      // voxels it draws, bit v - 1 (a chunk material's blocks), all by default
    uint hides[8];      // voxels that hide its faces, bit v - 1 (block_material_hides), all by default
} GpuMesher;

// a vertex's uints in vertex_lights: two for terrain (the sky's and blocks' corners)
static inline size_t gpu_mesher_light_stride(const GpuMesher* mesher) {
    return mesher->light_stride > 1 ? mesher->light_stride : 1;
}

// lighting for gpu_mesh_grid, as smooth lighting has it (lights3)
typedef struct {
    byte darklight;     // the least light, solids and dark corners
    byte sunlight;      // past the chunk's top
    uint solid[8];      // voxel v stops light when bit v - 1 is set (the realm's solidity)
    uint seals[8];      // a door's parts, bit v - 1: a face into one is lit flat by the darkest open air round it
} GpuMeshLighting;

// how gpu_mesher_draw lights a mesh
#define gpu_mesh_light_none 0       // each direction a fixed shade
#define gpu_mesh_light_face 1       // a face's corners averaged, flat
#define gpu_mesh_light_vertex 2     // each corner its light, blended across the face's two triangles (as cpu meshes)
#define gpu_mesh_light_pixel 3      // the 4 corner lights blended across the whole face (bilinear, no diagonal seam)

// what a vertex's w packs
static inline byte gpu_mesh_vertex_voxel(int w) { return w & 255; }
static inline byte gpu_mesh_vertex_direction(int w) { return (w >> 8) & 7; }
static inline byte gpu_mesh_vertex_light(int w) { return (w >> 11) & 255; }
static inline byte gpu_mesh_vertex_side(int w) { return (w >> 19) & 3; }

// the indirect draw's count, instances, first, base vertex, base instance
static const uint zox_gpu_mesh_command_reset[5] = { 0, 1, 0, 0, 0 };
static const uint zox_gpu_mesh_count_reset = 0;

#define zox_gpu_mesh_group_size 4   // invocations a group, per axis

static const char* zox_gpu_mesh_source =
"layout(local_size_x = 4, local_size_y = 4, local_size_z = 4) in;\n"
"layout(std430, binding = 0) readonly buffer Voxels { uint voxels[]; };\n"
"layout(std430, binding = 1) buffer Command { uint index_count; uint instance_count; uint first_index; uint base_vertex; uint base_instance; };\n"
"layout(std430, binding = 8) buffer Count { uint faces_wanted; };\n"
"layout(std430, binding = 2) writeonly buffer Vertices { vec4 vertices[]; };\n"
"layout(std430, binding = 3) writeonly buffer Indices { uint indices[]; };\n"
"layout(std430, binding = 4) readonly buffer Lights { uint lights[]; };\n"
"layout(std430, binding = 5) writeonly buffer VertexLights { uint vertex_lights[]; };\n"
"layout(std430, binding = 6) readonly buffer Uvs { vec2 uvs[]; };\n"
"layout(std430, binding = 7) writeonly buffer VertexUvs { vec2 vertex_uvs[]; };\n"
"layout(std430, binding = 9) writeonly buffer VertexColors { uint vertex_colors[]; };\n"
"layout(std430, binding = 10) buffer Scratch { uint scratch[]; };\n"
"uniform int depth;\n"
"uniform uint max_faces;\n"
"uniform int lit;\n"
"uniform int edge_faces;\n"
"uniform uint present;\n"
"uniform uint lights_present;\n"
"uniform uint light_stride;\n"     // uints a vertex in vertex_lights: 1, 2 for terrain (its sky's then blocks' corners)
"uniform uint blocks_offset;\n"    // where blocks' light starts in lights (the grid's cells after the sky's), 0 none
"uniform uint darklight;\n"
"uniform uint sunlight;\n"
"uniform uint solid[8];\n"
"uniform uint seals[8];\n"
"uniform uint heights[32];\n"
"uniform uint drawn[8];\n"
"uniform uint hides[8];\n"
"uniform int textured;\n"
"uniform int whole_texture;\n"
"uniform vec2 whole_uvs[24];\n"
"uniform uint face_corners[24];\n"
"uniform int colored;\n"
"uniform uint palette[256];\n"
"uniform uint occludes[8];\n"
"uniform vec4 place;\n"
"uniform int ambient;\n"
"uniform int sided;\n"
"uniform int greedy;\n"
"uniform int skinned;\n"
"uniform uint bones_count;\n"
"uniform uint parents[64];\n"
"\n"
"// does this mesh draw voxel v (its block material's), bit v - 1\n"
"bool is_drawn(uint v) {\n"
"    uint i = v - 1u;\n"
"    return v != 0u && ((drawn[i >> 5] >> (i & 31u)) & 1u) != 0u;\n"
"}\n"
"\n"
"// does voxel v hide this mesh's faces (block_material_hides), bit v - 1\n"
"bool hides_face(uint v) {\n"
"    uint i = v - 1u;\n"
"    return v != 0u && ((hides[i >> 5] >> (i & 31u)) & 1u) != 0u;\n"
"}\n"
"\n"

"bool outside(ivec3 p) {\n"
"    return any(lessThan(p, ivec3(0))) || any(greaterThanEqual(p, ivec3(1 << depth)));\n"
"}\n"
"\n"
"// the nearby chunk p is in (OCTREE_INDEX), p at most a voxel past the chunk\n"
"uint chunk_of(ivec3 p) {\n"
"    ivec3 s = ivec3(greaterThanEqual(p, ivec3(1 << depth))) - ivec3(lessThan(p, ivec3(0)));\n"
"    return uint((s.z + 1) * 9 + (s.y + 1) * 3 + (s.x + 1));\n"
"}\n"
"\n"
"// p's byte in the grids: x then y then z, a voxel of border\n"
"uint cell(ivec3 p) {\n"
"    int length = (1 << depth) + 2;\n"
"    return uint(((p.x + 1) * length + p.y + 1) * length + p.z + 1);\n"
"}\n"
"\n"
"// the voxel at p, a missing chunk's air\n"
"uint voxel_at(ivec3 p) {\n"
"    uint i = cell(p);\n"
"    return (voxels[i >> 2] >> ((i & 3u) * 8u)) & 255u;\n"
"}\n"
"\n"
"// is p in a chunk that isn't there\n"
"bool missing(ivec3 p) {\n"
"    return ((present >> chunk_of(p)) & 1u) == 0u;\n"
"}\n"
"\n"
"// the light at p in the lights from base (0 the sky's, blocks_offset blocks'), past in a chunk without lights\n"
"uint light_in(ivec3 p, uint past, uint base) {\n"
"    if (((lights_present >> chunk_of(p)) & 1u) == 0u) {\n"
"        return past;\n"
"    }\n"
"    uint i = cell(p) + base;\n"
"    return (lights[i >> 2] >> ((i & 3u) * 8u)) & 255u;\n"
"}\n"
"\n"
"// the sky's light at p, past (sunlight above, darklight elsewhere) in a chunk without lights\n"
"uint light_at(ivec3 p, uint past) {\n"
"    return light_in(p, past, 0u);\n"
"}\n"
"\n"
"// stops light: a voxel the realm calls solid (a missing chunk is air)\n"
"bool solid_at(ivec3 p) {\n"
"    uint v = voxel_at(p);\n"
"    if (v == 0u) {\n"
"        return false;\n"
"    }\n"
"    uint i = v - 1u;\n"
"    return ((solid[i >> 5] >> (i & 31u)) & 1u) != 0u;\n"
"}\n"
"\n"
"// a door's part: stops light only while shut, no cube (smooth_is_seal)\n"
"bool seal_at(ivec3 p) {\n"
"    uint v = voxel_at(p);\n"
"    if (v == 0u) {\n"
"        return false;\n"
"    }\n"
"    uint i = v - 1u;\n"
"    return ((seals[i >> 5] >> (i & 31u)) & 1u) != 0u;\n"
"}\n"
"\n"
"// left right down up back front (direction_left..direction_front)\n"
"const ivec3 directions[6] = ivec3[6](ivec3(-1, 0, 0), ivec3(1, 0, 0), ivec3(0, -1, 0), ivec3(0, 1, 0), ivec3(0, 0, -1), ivec3(0, 0, 1));\n"
"// a face's two axes along it (smooth_face_axes)\n"
"const int axis_a[6] = int[6](1, 1, 0, 0, 0, 0);\n"
"const int axis_b[6] = int[6](2, 2, 2, 2, 1, 1);\n"
"// each face's corners, counter clockwise seen from outside\n"
"const vec3 corners[24] = vec3[24](\n"
"    vec3(0, 0, 0), vec3(0, 0, 1), vec3(0, 1, 1), vec3(0, 1, 0),\n"
"    vec3(1, 0, 0), vec3(1, 1, 0), vec3(1, 1, 1), vec3(1, 0, 1),\n"
"    vec3(0, 0, 0), vec3(1, 0, 0), vec3(1, 0, 1), vec3(0, 0, 1),\n"
"    vec3(0, 1, 0), vec3(0, 1, 1), vec3(1, 1, 1), vec3(1, 1, 0),\n"
"    vec3(0, 0, 0), vec3(0, 1, 0), vec3(1, 1, 0), vec3(1, 0, 0),\n"
"    vec3(0, 0, 1), vec3(1, 0, 1), vec3(1, 1, 1), vec3(0, 1, 1));\n"
"\n"
"ivec3 unit(int axis) {\n"
"    return ivec3(axis == 0 ? 1 : 0, axis == 1 ? 1 : 0, axis == 2 ? 1 : 0);\n"
"}\n"
"\n"
"// a face's 4 corner lights from base's lights (light_in), byte s the corner on side s (bit 0 its +a side, bit 1 its\n"
"//  +b side); past_up, past_side past the world: the sky's sunlight above and darklight round, blocks' none\n"
"uint face_lights_in(ivec3 p, int d, uint base, uint past_up, uint past_side) {\n"
"    uint past = d == 3 ? past_up : past_side;\n"
"    ivec3 f = p + directions[d];\n"
"    ivec3 a = unit(axis_a[d]);\n"
"    ivec3 b = unit(axis_b[d]);\n"
"    uint face_light = light_in(f, past, base);\n"
"    // into a door's part: flat, the darkest open air across it (smooth_seal_light)\n"
"    if (seal_at(f)) {\n"
"        uint darkest = 256u;\n"
"        for (int sa = -1; sa <= 1; sa++) {\n"
"            for (int sb = -1; sb <= 1; sb++) {\n"
"                ivec3 q = f + a * sa + b * sb;\n"
"                if ((sa != 0 || sb != 0) && !solid_at(q) && !seal_at(q)) {\n"
"                    darkest = min(darkest, light_in(q, past, base));\n"
"                }\n"
"            }\n"
"        }\n"
"        uint sealed = darkest > 255u ? face_light : darkest;\n"
"        return sealed | (sealed << 8) | (sealed << 16) | (sealed << 24);\n"
"    }\n"
"    uint corners_light = 0u;\n"
"    for (int s = 0; s < 4; s++) {\n"
"        ivec3 edge_a = f + a * ((s & 1) != 0 ? 1 : -1);\n"
"        ivec3 edge_b = f + b * ((s & 2) != 0 ? 1 : -1);\n"
"        ivec3 corner = edge_a + edge_b - f;\n"
"        uint corner_light = solid_at(edge_a) && solid_at(edge_b) ? darklight : light_in(corner, past, base);\n"
"        uint light = (face_light + light_in(edge_a, past, base) + light_in(edge_b, past, base) + corner_light) / 4u;\n"
"        corners_light |= light << (8 * s);\n"
"    }\n"
"    return corners_light;\n"
"}\n"
"\n"
"// a face's 4 corner sky lights (face_lights_in)\n"
"uint face_lights(ivec3 p, int d) {\n"
"    return face_lights_in(p, d, 0u, sunlight, darklight);\n"
"}\n"
"\n"
"// darkens a corner (ambient occlusion): a voxel that occludes, bit v - 1\n"
"uint occludes_at(ivec3 p) {\n"
"    uint v = voxel_at(p);\n"
"    uint i = v - 1u;\n"
"    return v != 0u && ((occludes[i >> 5] >> (i & 31u)) & 1u) != 0u ? 1u : 0u;\n"
"}\n"
"\n"
"// a corner's colour, as the cpu's (add_voxel_face_colors_ao_27): its two edge voxels and the corner voxel past the face\n"
"// without ambient occlusion each direction a shade (add_voxel_face_colors): left right down up back front\n"
"const float unlit_shades[6] = float[6](0.55, 0.76, 0.33, 1.0, 0.66, 0.44);\n"
"\n"
"uint corner_color(uint color, ivec3 p, int d, int s) {\n"
"    if (ambient == 0) {\n"
"        uint shaded = color & 0xFF000000u;\n"
"        for (int k = 0; k < 3; k++) {\n"
"            shaded |= min(uint(float((color >> (8 * k)) & 255u) * unlit_shades[d]), 255u) << (8 * k);\n"
"        }\n"
"        return shaded;\n"
"    }\n"
"    ivec3 f = p + directions[d];\n"
"    ivec3 edge_a = f + unit(axis_a[d]) * ((s & 1) != 0 ? 1 : -1);\n"
"    ivec3 edge_b = f + unit(axis_b[d]) * ((s & 2) != 0 ? 1 : -1);\n"
"    uint n1 = occludes_at(edge_a);\n"
"    uint n2 = occludes_at(edge_b);\n"
"    uint n3 = occludes_at(edge_a + edge_b - f);\n"
"    uint count = n1 + n2 + n3;\n"
"    float ao = (n1 + n2 == 2u || count == 3u) ? " zox_ao_string(ao_corner_darkness) " : (count == 2u ? "
    zox_ao_string(ao_edge_darkness) " : (count == 1u ? " zox_ao_string(ao_small_darkness) " : "
    zox_ao_string(ao_no_neighbors) "));\n"
"    uint result = color & 0xFF000000u;\n"
"    for (int k = 0; k < 3; k++) {\n"
"        float c = float((color >> (8 * k)) & 255u) * ao;\n"
"        result |= min(uint(c), 255u) << (8 * k);\n"
"    }\n"
"    return result;\n"
"}\n"
"\n"
"// a cell's bone (255 air), the lights grid's second half (skinned)\n"
"uint bone_at(ivec3 p) {\n"
"    int length = (1 << depth) + 2;\n"
"    uint i = cell(p) + uint((length * length * length + 3) & ~3);\n"
"    return (lights[i >> 2] >> ((i & 3u) * 8u)) & 255u;\n"
"}\n"
"\n"
"uint parent_of(uint b) {\n"
"    return (parents[b >> 2] >> ((b & 3u) * 8u)) & 255u;\n"
"}\n"
"\n"
"bool bones_joined(uint x, uint y) {\n"
"    return x < bones_count && y < bones_count && (parent_of(x) == y || parent_of(y) == x);\n"
"}\n"
"\n"
"// a vertex's bones (bone_parts_vertex): of its corner's 8 cells' bones joined to its face's (through each other too),\n"
"//  the two most of them are, weighted by their counts: { bone, other bone, its weight, 0 }\n"
"uint corner_bones(ivec3 k, uint bone) {\n"
"    uint kinds[8];\n"
"    uint counts[8];\n"
"    bool joined[8];\n"
"    int count = 0;\n"
"    for (int i = 0; i < 8; i++) {\n"
"        uint at = bone_at(k + ivec3(-1 + (i & 1), -1 + ((i >> 1) & 1), -1 + ((i >> 2) & 1)));\n"
"        if (at == 255u) {\n"
"            continue;\n"
"        }\n"
"        int j = 0;\n"
"        while (j < count && kinds[j] != at) {\n"
"            j++;\n"
"        }\n"
"        if (j == count) {\n"
"            kinds[count] = at;\n"
"            counts[count] = 0u;\n"
"            joined[count] = at == bone;\n"
"            count++;\n"
"        }\n"
"        counts[j]++;\n"
"    }\n"
"    bool found = false;\n"
"    for (int i = 0; i < count; i++) {\n"
"        found = found || joined[i];\n"
"    }\n"
"    for (int i = 0; i < count && !found; i++) {\n"
"        joined[i] = true;\n"
"    }\n"
"    for (bool grew = true; grew;) {\n"
"        grew = false;\n"
"        for (int i = 0; i < count; i++) {\n"
"            for (int j = 0; j < count && !joined[i]; j++) {\n"
"                if (joined[j] && bones_joined(kinds[i], kinds[j])) {\n"
"                    joined[i] = true;\n"
"                    grew = true;\n"
"                }\n"
"            }\n"
"        }\n"
"    }\n"
"    int first = -1;\n"
"    int second = -1;\n"
"    for (int i = 0; i < count; i++) {\n"
"        if (!joined[i]) {\n"
"            continue;\n"
"        }\n"
"        if (first < 0 || counts[i] > counts[first] || (counts[i] == counts[first] && kinds[i] < kinds[first])) {\n"
"            second = first;\n"
"            first = i;\n"
"        } else if (second < 0 || counts[i] > counts[second] || (counts[i] == counts[second] && kinds[i] < kinds[second])) {\n"
"            second = i;\n"
"        }\n"
"    }\n"
"    if (first < 0) {\n"
"        return bone | (bone << 8);\n"
"    }\n"
"    if (second < 0) {\n"
"        return kinds[first] | (kinds[first] << 8);\n"
"    }\n"
"    int low = kinds[first] < kinds[second] ? first : second;\n"
"    uint total = counts[first] + counts[second];\n"
"    uint low_weight = (255u * counts[low] + total / 2u) / total;\n"
"    int lead = kinds[second] == bone ? second : first;\n"
"    int other = lead == first ? second : first;\n"
"    uint weight = other == low ? low_weight : 255u - low_weight;\n"
"    return kinds[lead] | (kinds[other] << 8) | (weight << 16);\n"
"}\n"
"\n"
"// does a voxel's face that way show: into a missing chunk as edge_faces says (the top always), else unless hidden\n"
"bool face_shows(ivec3 p, int d) {\n"
"    ivec3 n = p + directions[d];\n"
"    if (outside(n) && missing(n)) {\n"
"        return edge_faces != 0 || d == 3;\n"
"    }\n"
"    if (sided != 0) {\n"
"        uint i = cell(n);\n"
"        uint sides = (lights[i >> 2] >> ((i & 3u) * 8u)) & 255u;\n"
"        return ((sides >> uint(d ^ 1)) & 1u) == 0u;\n"
"    }\n"
"    return !hides_face(voxel_at(n));\n"
"}\n"
"// greedy (colored): a face's corners, its colours and bones; false if it doesn't show\n"
"bool greedy_face(ivec3 p, int d, out uint colours[4], out uint bones[4]) {\n"
"    uint voxel = voxel_at(p);\n"
"    if (outside(p) || !is_drawn(voxel) || !face_shows(p, d)) {\n"
"        return false;\n"
"    }\n"
"    uint face_bone = 0u;\n"
"    if (skinned != 0) {\n"
"        face_bone = bone_at(p);\n"
"        face_bone = face_bone != 255u ? face_bone : bone_at(p + directions[d]);\n"
"        face_bone = face_bone != 255u ? face_bone : 0u;\n"
"    }\n"
"    for (int c = 0; c < 4; c++) {\n"
"        vec3 corner = corners[d * 4 + c];\n"
"        int s = (corner[axis_a[d]] > 0.5 ? 1 : 0) | (corner[axis_b[d]] > 0.5 ? 2 : 0);\n"
"        colours[c] = corner_color(palette[voxel], p, d, s);\n"
"        bones[c] = skinned != 0 ? corner_bones(p + ivec3(corner), face_bone) : 0u;\n"
"    }\n"
"    return true;\n"
"}\n"
"\n"
"bool greedy_uniform(uint colours[4], uint bones[4]) {\n"
"    return colours[1] == colours[0] && colours[2] == colours[0] && colours[3] == colours[0] &&\n"
"        bones[1] == bones[0] && bones[2] == bones[0] && bones[3] == bones[0];\n"
"}\n"
"\n"
"// a slice's cell: slice along its normal, u and v along its face's axes\n"
"ivec3 greedy_cell(int d, int slice, int u, int v) {\n"
"    ivec3 p = ivec3(0);\n"
"    p[d >> 1] = slice;\n"
"    p[axis_a[d]] = u;\n"
"    p[axis_b[d]] = v;\n"
"    return p;\n"
"}\n"
"\n"
"// a quad w by h from p's face, its corners' values\n"
"void greedy_emit(ivec3 p, int d, int w, int h, uint colours[4], uint bones[4]) {\n"
"    uint face = atomicAdd(faces_wanted, 1u);\n"
"    if (face >= max_faces) {\n"
"        return;\n"
"    }\n"
"    atomicAdd(index_count, 6u);\n"
"    uint v = face * 4u;\n"
"    for (int c = 0; c < 4; c++) {\n"
"        vec3 corner = corners[d * 4 + c];\n"
"        if (corner[axis_a[d]] > 0.5) {\n"
"            corner[axis_a[d]] = float(w);\n"
"        }\n"
"        if (corner[axis_b[d]] > 0.5) {\n"
"            corner[axis_b[d]] = float(h);\n"
"        }\n"
"        vertices[v + uint(c)] = vec4(place.xyz + (vec3(p) + corner) * place.w, float(d) * 256.0);\n"
"        vertex_colors[v + uint(c)] = colours[c];\n"
"        if (skinned != 0) {\n"
"            vertex_lights[v + uint(c)] = bones[c];\n"
"        }\n"
"    }\n"
"    uint i = face * 6u;\n"
"    indices[i] = v;\n"
"    indices[i + 1u] = v + 1u;\n"
"    indices[i + 2u] = v + 2u;\n"
"    indices[i + 3u] = v;\n"
"    indices[i + 4u] = v + 2u;\n"
"    indices[i + 5u] = v + 3u;\n"
"}\n"
"\n"
"// greedy's keys (pass 1, a voxel an invocation): each face's 3 uints in scratch: its colour (its glow the top byte),\n"
"//  its bones, and its flags and run: bit 30 its corners alike, bit 31 uneven (its own quad), the low 16 its run's width\n"
"//  (pass 2) if it starts one; 0 no face\n"
"uint greedy_key_index(ivec3 p, int d) {\n"
"    int size = 1 << depth;\n"
"    return uint(((d * size + p.x) * size + p.y) * size + p.z) * 3u;\n"
"}\n"
"\n"
"void greedy_keys() {\n"
"    ivec3 p = ivec3(gl_GlobalInvocationID);\n"
"    if (outside(p)) {\n"
"        return;\n"
"    }\n"
"    uint colours[4];\n"
"    uint bones[4];\n"
"    for (int d = 0; d < 6; d++) {\n"
"        uint k = greedy_key_index(p, d);\n"
"        scratch[k] = 0u;\n"
"        if (!greedy_face(p, d, colours, bones)) {\n"
"            scratch[k + 2u] = 0u;\n"
"        } else if (greedy_uniform(colours, bones)) {\n"
"            scratch[k] = colours[0];\n"
"            scratch[k + 1u] = bones[0];\n"
"            scratch[k + 2u] = 1u << 30;\n"
"        } else {\n"
"            scratch[k + 2u] = 1u << 31;\n"
"        }\n"
"    }\n"
"}\n"
"\n"
"// faces at k and l merge: both uniform, the same colour and bones\n"
"bool greedy_matches(uint k, uint l) {\n"
"    return (scratch[k + 2u] & (1u << 30)) != 0u && (scratch[l + 2u] & (1u << 30)) != 0u &&\n"
"        scratch[k] == scratch[l] && scratch[k + 1u] == scratch[l + 1u];\n"
"}\n"
"\n"
"// a row's invocation: x its row (v), y its slice, z its direction; false past the grid\n"
"bool greedy_row(out int v, out int slice, out int d) {\n"
"    v = int(gl_GlobalInvocationID.x);\n"
"    slice = int(gl_GlobalInvocationID.y);\n"
"    d = int(gl_GlobalInvocationID.z);\n"
"    int size = 1 << depth;\n"
"    return d < 6 && v < size && slice < size;\n"
"}\n"
"\n"
"// pass 2, a row each: its runs, the longest strips of matching faces, each's width at its first face (fun/greedy.c)\n"
"void greedy_runs() {\n"
"    int v, slice, d;\n"
"    if (!greedy_row(v, slice, d)) {\n"
"        return;\n"
"    }\n"
"    int size = 1 << depth;\n"
"    for (int u = 0; u < size;) {\n"
"        uint k = greedy_key_index(greedy_cell(d, slice, u, v), d);\n"
"        if ((scratch[k + 2u] & (1u << 30)) == 0u) {\n"
"            u++;\n"
"            continue;\n"
"        }\n"
"        int w = 1;\n"
"        while (u + w < size && greedy_matches(k, greedy_key_index(greedy_cell(d, slice, u + w, v), d))) {\n"
"            w++;\n"
"        }\n"
"        scratch[k + 2u] = (1u << 30) | uint(w);\n"
"        u += w;\n"
"    }\n"
"}\n"
"\n"
"// pass 3, a row each: a run starts a quad unless the row before has the same one, growing down rows that do; an\n"
"//  uneven face is its own quad\n"
"void greedy_quads() {\n"
"    int v, slice, d;\n"
"    if (!greedy_row(v, slice, d)) {\n"
"        return;\n"
"    }\n"
"    int size = 1 << depth;\n"
"    uint colours[4];\n"
"    uint bones[4];\n"
"    for (int u = 0; u < size; u++) {\n"
"        ivec3 p = greedy_cell(d, slice, u, v);\n"
"        uint k = greedy_key_index(p, d);\n"
"        if ((scratch[k + 2u] & (1u << 31)) != 0u) {\n"
"            greedy_face(p, d, colours, bones);\n"
"            greedy_emit(p, d, 1, 1, colours, bones);\n"
"            continue;\n"
"        }\n"
"        uint w = scratch[k + 2u] & 0xFFFFu;\n"
"        if (w == 0u) {\n"
"            continue;\n"
"        }\n"
"        if (v > 0) {\n"
"            uint above = greedy_key_index(greedy_cell(d, slice, u, v - 1), d);\n"
"            if ((scratch[above + 2u] & 0xFFFFu) == w && greedy_matches(k, above)) {\n"
"                continue;\n"
"            }\n"
"        }\n"
"        int h = 1;\n"
"        while (v + h < size) {\n"
"            uint below = greedy_key_index(greedy_cell(d, slice, u, v + h), d);\n"
"            if ((scratch[below + 2u] & 0xFFFFu) != w || !greedy_matches(k, below)) {\n"
"                break;\n"
"            }\n"
"            h++;\n"
"        }\n"
"        uint c = scratch[k];\n"
"        uint b = scratch[k + 1u];\n"
"        colours = uint[4](c, c, c, c);\n"
"        bones = uint[4](b, b, b, b);\n"
"        greedy_emit(p, d, int(w), h, colours, bones);\n"
"    }\n"
"}\n"
"uint border_sample(uint index) {\n"
"    return (voxels[index >> 2] >> ((index & 3u) * 8u)) & 255u;\n"
"}\n"
"uint subface_lights(uint lights4, ivec2 sub, int k) {\n"
"    vec4 light = vec4(lights4 & 255u, (lights4 >> 8) & 255u, (lights4 >> 16) & 255u, lights4 >> 24);\n"
"    uint packed_light = 0u;\n"
"    for (int s = 0; s < 4; s++) {\n"
"        vec2 ab = vec2(sub + ivec2(s & 1, s >> 1)) / float(k);\n"
"        float value = mix(mix(light.x, light.y, ab.x), mix(light.z, light.w, ab.x), ab.y);\n"
"        packed_light |= uint(value) << (8*s);\n"
"    }\n"
"    return packed_light;\n"
"}\n"
"\n""void main() {\n"
"    if (greedy == 1) {\n"
"        greedy_keys();\n"
"        return;\n"
"    }\n"
"    if (greedy == 2) {\n"
"        greedy_runs();\n"
"        return;\n"
"    }\n"
"    if (greedy == 3) {\n"
"        greedy_quads();\n"
"        return;\n"
"    }\n"
"    ivec3 p = ivec3(gl_GlobalInvocationID);\n"
"    if (outside(p)) {\n"
"        return;\n"
"    }\n"
"    uint voxel = voxel_at(p);\n"
"    if (!is_drawn(voxel)) {\n"
"        return;\n"
"    }\n"
"    // a lower block (flowing water): its top at its height, when its top shows\n"
"    uint height = (heights[(voxel - 1u) >> 3] >> (((voxel - 1u) & 7u) * 4u)) & 15u;\n"
"    bool shows[6];\n"
"    bool any_shows = false;\n"
"    for (int d = 0; d < 6; d++) {\n"
"        shows[d] = face_shows(p, d);\n"
"        any_shows = any_shows || shows[d];\n"
"    }\n"
"    if (!any_shows) return;\n"     // the cpu mesher builds no steps for a wholly hidden voxel either
"    bool lowered = height != 0u && shows[3];\n"
"    float top = height != 0u ? float(height) / 8.0 : 1.0;\n"
"    for (int d = 0; d < 6; d++) {\n"
"        // a step: a side hidden by the material's own lower (water hides water) shows over it, from its top up to\n"
"        //  this one's (build_grid.c build_textured_grid_steps): a source's side over flowing water was left open\n"
"        bool step = false;\n"
"        float below = 0.0;\n"
"        if (!shows[d]) {\n"
"            if (d == 2 || d == 3) {\n"
"                continue;\n"
"            }\n"
"            uint neighbour = voxel_at(p + directions[d]);\n"
"            if (!is_drawn(neighbour)) {\n"
"                continue;\n"
"            }\n"
"            uint neighbour_height = (heights[(neighbour - 1u) >> 3] >> (((neighbour - 1u) & 7u) * 4u)) & 15u;\n"
"            below = neighbour_height != 0u ? float(neighbour_height) / 8.0 : 1.0;\n"
"            if (below >= top) {\n"
"                continue;\n"
"            }\n"
"            step = true;\n"
"        }\n"
"        uint face_light4 = lit != 0 ? face_lights(p, d) : 0xFFFFFFFFu;\n"
"        // blocks' light (glow stones, lamps), terrain's: none past the world\n"
"        uint face_block4 = lit != 0 && blocks_offset != 0u ? face_lights_in(p, d, blocks_offset, 0u, 0u) : 0u;\n""        // its bone (bone_parts_face): its voxel's, or the one in front if its part's air, else the first\n"
"        uint face_bone = 0u;\n"
"        if (skinned != 0) {\n"
"            face_bone = bone_at(p);\n"
"            face_bone = face_bone != 255u ? face_bone : bone_at(p + directions[d]);\n"
"            face_bone = face_bone != 255u ? face_bone : 0u;\n"
"        }\n"
"        int k = 1;\n"
"        uint tile = 0u;\n"
"        if ((present & 0x80000000u) != 0u && outside(p + directions[d])) {\n"
"            int size = 1 << depth, length = size + 2;\n"
"            uint header = uint((length * length * length + 3) / 4);\n"
"            uint plane = voxels[header + 1u + uint(d)];\n"
"            if (plane != 0u) {\n"
"                int span = 1 << int(plane & 15u);\n"
"                tile = (header + 7u) * 4u + (plane >> 4) - 1u\n"
"                    + uint((p[axis_a[d]] * size + p[axis_b[d]]) * span * span);\n"
"                if (border_sample(tile) != 0u) k = span;\n"
"            }\n"
"        }\n"
"        for (int t = 0; t < k*k; t++) {\n"
"            if (k > 1 && border_sample(tile + uint(t)) != 2u) continue;\n"
"            ivec2 sub = ivec2(t/k, t%k);\n"
"            uint sky = k > 1 ? subface_lights(face_light4, sub, k) : face_light4;\n"
"            uint block = k > 1 ? subface_lights(face_block4, sub, k) : face_block4;\n"
"            // every face counted, only those with room written and drawn\n"
"            uint face = atomicAdd(faces_wanted, 1u);\n"
"            if (face >= max_faces) {\n"
"                continue;\n"
"            }\n"
"            atomicAdd(index_count, 6u);\n"
"            uint v = face * 4u;\n"
"            for (int c = 0; c < 4; c++) {\n"
"                vec3 corner = corners[d * 4 + c];\n"
"                if (textured != 0) {\n"
"                    // the tilemap's uv for this corner: its block's, its direction's, the cpu's corner at it\n"
"                    uint bits = uint(corner.x > 0.5) | (uint(corner.y > 0.5) << 1) | (uint(corner.z > 0.5) << 2);\n"
"                    uint uv_corner = 0u;\n"
"                    for (uint j = 0u; j < 4u; j++) {\n"
"                        if (face_corners[uint(d) * 4u + j] == bits) {\n"
"                            uv_corner = j;\n"
"                        }\n"
"                    }\n"
"                    uint base = (voxel - 1u) * 24u + uint(d)*4u;\n"
"                    uint face_base = uint(d) * 4u;\n"
"                    vec2 uv0 = whole_texture != 0 ? whole_uvs[face_base] : uvs[base];\n"
"                    if (k == 1) vertex_uvs[v + uint(c)] = whole_texture != 0 ? whole_uvs[face_base + uv_corner] : uvs[base + uv_corner];\n"
"                    else {\n"
"                        vec2 uv1 = whole_texture != 0 ? whole_uvs[face_base + 1u] : uvs[base + 1u];\n"
"                        vec2 uv3 = whole_texture != 0 ? whole_uvs[face_base + 3u] : uvs[base + 3u];\n"
"                        vec2 ab = (vec2(sub) + vec2(corner[axis_a[d]], corner[axis_b[d]])) / float(k);\n"
"                        vertex_uvs[v + uint(c)] = uv0 + ab.x*(uv3-uv0) + ab.y*(uv1-uv0);\n"
"                    }\n"
"                }\n"
"                int s = int(corner[axis_a[d]]) | (int(corner[axis_b[d]]) << 1);\n"
"                if (k > 1) {\n"
"                    corner[axis_a[d]] = (float(sub.x) + corner[axis_a[d]]) / float(k);\n"
"                    corner[axis_b[d]] = (float(sub.y) + corner[axis_b[d]]) / float(k);\n"
"                }\n"
"                if (step) {\n"
"                    corner.y = corner.y > 0.5 ? top : below;\n"
"                } else if (lowered) {\n"
"                    corner.y *= top;\n"
"                }\n"
"                uint light = (sky >> (8 * s)) & 255u;\n"
"                float w = float(voxel) + float(d) * 256.0 + float(light) * 2048.0 + float(s) * 524288.0;\n"
"                if (colored != 0) {\n"
"                    vertices[v + uint(c)] = vec4(place.xyz + (vec3(p) + corner) * place.w, w);\n"
"                    vertex_colors[v + uint(c)] = corner_color(palette[voxel], p, d, s);\n"
"                    if (skinned != 0) {\n"
"                        vertex_lights[v + uint(c)] = corner_bones(p + ivec3(corner), face_bone);\n"
"                    }\n"
"                } else {\n"
"                    vertices[v + uint(c)] = vec4(vec3(p) + corner, w);\n"
"                    vertex_lights[(v + uint(c)) * light_stride] = sky;\n"
"                    if (light_stride == 2u) {\n"
"                        vertex_lights[(v + uint(c)) * 2u + 1u] = block;\n"
"                    }\n"
"                }\n"
"            }\n"
"            uint i = face * 6u;\n"
"            indices[i] = v;\n"
"            indices[i + 1u] = v + 1u;\n"
"            indices[i + 2u] = v + 2u;\n"
"            indices[i + 3u] = v;\n"
"            indices[i + 4u] = v + 2u;\n"
"            indices[i + 5u] = v + 3u;\n"
"        }\n"
"    }\n"
"}\n";

// drawing a gpu mesh: colours from the model's palette, each direction a shade, lit by light_mode (gpu_mesh_light_*)
#define zox_gpu_mesh_colors_max 64
static const char* zox_gpu_mesh_vertex_source =
"layout(location = 0) in vec4 vertex;\n"
"layout(location = 1) in uint face_lights;\n"
"uniform mat4 camera_matrix;\n"
"uniform vec4 transform;\n"
"uniform vec4 colors[64];\n"
"out vec3 base;\n"
"out float vertex_light;\n"
"out vec2 side;\n"
"flat out vec4 corner_lights;\n"
"const float shades[6] = float[6](0.72, 0.86, 0.5, 1.0, 0.64, 0.92);\n"
"void main() {\n"
"    gl_Position = camera_matrix * vec4(transform.xyz + vertex.xyz * transform.w, 1.0);\n"
"    int w = int(vertex.w + 0.5);\n"
"    int direction = (w >> 8) & 7;\n"
"    int s = (w >> 19) & 3;\n"
"    base = colors[((w & 255) + 63) % 64].rgb * shades[direction];\n"
"    vertex_light = float((w >> 11) & 255) / 255.0;\n"
"    side = vec2(float(s & 1), float(s >> 1));\n"
"    corner_lights = vec4(float(face_lights & 255u), float((face_lights >> 8) & 255u),\n"
"        float((face_lights >> 16) & 255u), float(face_lights >> 24)) / 255.0;\n"
"}\n";
static const char* zox_gpu_mesh_fragment_source =
"in vec3 base;\n"
"in float vertex_light;\n"
"in vec2 side;\n"
"flat in vec4 corner_lights;\n"
"uniform int light_mode;\n"
"out vec4 frag_color;\n"
"void main() {\n"
"    float light = 1.0;\n"
"    if (light_mode == 1) {\n"
"        light = dot(corner_lights, vec4(0.25));\n"
"    } else if (light_mode == 2) {\n"
"        light = vertex_light;\n"
"    } else if (light_mode == 3) {\n"
"        light = mix(mix(corner_lights.x, corner_lights.y, side.x), mix(corner_lights.z, corner_lights.w, side.x), side.y);\n"
"    }\n"
"    frag_color = vec4(base * light, 1.0);\n"
"}\n";

// drawing a textured gpu chunk mesh, as textured3D draws a cpu one: the tilemap's texel times its light (its face's 4
//  corner lights blended across the face, no diagonal seam), its glow (its voxel's, glows: BlockGlow), brightness and fog
//  - transform: xyz unused, w a voxel's size; shading: x brightness
static const char* zox_gpu_mesh_textured_vertex_source =
"layout(location = 0) in vec4 vertex;\n"
"layout(location = 1) in uvec2 face_lighting;\n"  // its 4 corners' sky then blocks' light
"layout(location = 2) in vec2 vertex_uv;\n"
"uniform mat4 mvp_matrix;\n"
"uniform vec4 transform;\n"
"uniform vec4 glows[64];\n"     // each voxel value's glow, 0 to 1 (BlockGlow), 4 a vec4
"out vec2 uv;\n"
"out vec2 side;\n"
"flat out vec4 corner_lights;\n"
"flat out vec4 corner_blocks;\n"
"flat out float glow;\n"
"void main() {\n"
"    gl_Position = mvp_matrix * vec4(vertex.xyz * transform.w, 1.0);\n"
"    uv = vertex_uv;\n"
"    int voxel = int(vertex.w + 0.5) & 255;\n"
"    glow = glows[voxel >> 2][voxel & 3];\n"
"    int s = (int(vertex.w + 0.5) >> 19) & 3;\n"
"    side = vec2(float(s & 1), float(s >> 1));\n"
"    corner_lights = vec4(float(face_lighting.x & 255u), float((face_lighting.x >> 8) & 255u),\n"
"        float((face_lighting.x >> 16) & 255u), float(face_lighting.x >> 24)) / 255.0;\n"
"    corner_blocks = vec4(float(face_lighting.y & 255u), float((face_lighting.y >> 8) & 255u),\n"
"        float((face_lighting.y >> 16) & 255u), float(face_lighting.y >> 24)) / 255.0;\n"
"}\n";
static const char* zox_gpu_mesh_textured_fragment_source =
"uniform vec4 shading;\n"
"uniform sampler2D zexture;\n"
"in vec2 uv;\n"
"in vec2 side;\n"
"flat in vec4 corner_lights;\n"
"flat in vec4 corner_blocks;\n"
"flat in float glow;\n"
"out vec4 frag_color;\n"
"const float GLOW = 3.0;\n"     // as textured3D's: a glowing face lit fully, up to this much past white
"void main() {\n"
#ifdef zox_gpu_uv_debug
"    frag_color = vec4(uv, 0.0, 1.0);\n"
"    return;\n"
#endif
"    vec4 texel = texture(zexture, uv);\n"
"    if (texel.a <= 0.0) {\n"
"        discard;\n"
"    }\n"
"    float light = mix(mix(corner_lights.x, corner_lights.y, side.x), mix(corner_lights.z, corner_lights.w, side.x), side.y);\n"
"    float block = mix(mix(corner_blocks.x, corner_blocks.y, side.x), mix(corner_blocks.z, corner_blocks.w, side.x), side.y);\n"
"    vec3 color = texel.rgb * (glow > 0.0 ? vec3(1.0) : zox_light(light, block)) * (1.0 + glow * GLOW) * shading.x;\n"
"    frag_color = vec4(zox_fog(color), texel.a);\n"
"}\n";

// a grid's bytes uploaded: (2^depth + 2)^3 rounded up to whole uints (depth 0's 27 is 28), grids are made that big
//  (every build: the grids are filled without compute too, web)
static inline size_t gpu_mesh_grid_bytes(byte depth) {
    const size_t length = octree_size(depth) + 2;
    return (length * length * length + 3) & ~(size_t) 3;
}

// greedy's scratch for a grid at depth: each face's key, bones and run (3 uints, 6 faces a voxel)
static inline size_t gpu_mesh_greedy_bytes(byte depth) {
    const size_t size = octree_size(depth);
    return 6 * size * size * size * 3 * sizeof(uint);
}

// the faces gpu_mesh_grid will write for a grid, the shader's rule (face_shows) on the cpu: a mesh's room grows to
//  fit before it's dispatched, so it never overflows (one that did drew the faces that fit, then nothing until it was
//  meshed again bigger: chunks flickered as they remeshed, tst chunk_mesh_flicker)
static inline uint gpu_mesh_grid_faces(const GpuMesher* mesher, const byte* voxels, byte depth, uint present) {
    const int size = octree_size(depth);
    const int length = size + 2;
    const int3 directions[6] = { { -1, 0, 0 }, { 1, 0, 0 }, { 0, -1, 0 }, { 0, 1, 0 }, { 0, 0, -1 }, { 0, 0, 1 } };
    voxel_borders borders = {0};
    if (present & voxel_border_present) {
        const byte* trailer = voxels + gpu_mesh_grid_bytes(depth);
        memcpy(borders.plane, trailer + sizeof(uint), sizeof(borders.plane));
        borders.samples = (byte*)trailer + 7 * sizeof(uint);
    }
    uint faces = 0;
    for (int x = 0; x < size; x++)
    for (int y = 0; y < size; y++)
    for (int z = 0; z < size; z++) {
        const byte voxel = voxels[((x + 1) * length + y + 1) * length + z + 1];
        if (!voxel || !((mesher->drawn[(voxel - 1) >> 5] >> ((voxel - 1) & 31)) & 1)) {
            continue;
        }
        uint shows = 0;
        for (byte d = 0; d < 6; d++) {
            const int3 n = { x + directions[d].x, y + directions[d].y, z + directions[d].z };
            if (n.x < 0 || n.y < 0 || n.z < 0 || n.x >= size || n.y >= size || n.z >= size) {
                const int sx = n.x < 0 ? -1 : n.x >= size, sy = n.y < 0 ? -1 : n.y >= size, sz = n.z < 0 ? -1 : n.z >= size;
                const uint chunk = (sz + 1) * 9 + (sy + 1) * 3 + (sx + 1);
                if (!((present >> chunk) & 1)) {
                    const byte shown = mesher->edge_faces || d == 3;
                    faces += shown;
                    shows |= shown << d;
                    continue;
                }
                int k;
                const byte* tile = voxel_border_tile(&borders, d, size, x, y, z, &k);
                if (tile) {
                    int exposed = 0;
                    for (int t = 0; t < k*k; t++) exposed += tile[t] == 2;
                    faces += exposed;
                    shows |= (exposed != 0) << d;
                    continue;
                }
            }
            const byte other = voxels[((n.x + 1) * length + n.y + 1) * length + n.z + 1];
            const byte shown = !(other && ((mesher->hides[(other - 1) >> 5] >> ((other - 1) & 31)) & 1));
            faces += shown;
            shows |= shown << d;
        }
        if (!shows) {
            continue;
        }
        const uint top = (mesher->heights[(voxel - 1) >> 3] >> (((voxel - 1) & 7) * 4)) & 15;
        const uint top_full = top ? top : 8;
        for (byte d = 0; d < 6; d++) {
            if ((shows & (1u << d)) || d == 2 || d == 3) {
                continue;
            }
            const int3 n = { x + directions[d].x, y + directions[d].y, z + directions[d].z };
            const byte other = voxels[((n.x + 1) * length + n.y + 1) * length + n.z + 1];
            if (!other || !((mesher->drawn[(other - 1) >> 5] >> ((other - 1) & 31)) & 1)) {
                continue;
            }
            const uint below = (mesher->heights[(other - 1) >> 3] >> (((other - 1) & 7) * 4)) & 15;
            faces += (below ? below : 8) < top_full;
        }
    }
    return faces;
}

#if (defined(zox_opengl) || defined(zox_vulkan)) && !defined(zox_disable_compute)

// the textured chunk draw program, 0 without compute
uint gpu_mesh_textured_program() {
    if (!zox_gpu_compute_supported()) {
        return 0;
    }
    // the camera's view block before each stage, as file shaders get it (res/shaders/view.glsl)
    char* vertex = shader_add_view(zox_gpu_mesh_textured_vertex_source, 0);
    char* fragment = shader_add_view(zox_gpu_mesh_textured_fragment_source, 1);
    const uint program = vertex && fragment ? zox_gpu_draw_program(vertex, fragment) : 0;
    free(vertex);
    free(fragment);
    return program;
}

// a mesher with room for max_faces faces, 1 on success (needs a compute capable context)
byte gpu_mesher_create(GpuMesher* mesher, uint max_faces) {
    memset(mesher, 0, sizeof(GpuMesher));
    if (!zox_gpu_compute_supported()) {
        return 0;
    }
    mesher->program = zox_gpu_compute_program(zox_gpu_mesh_source);
    if (!mesher->program) {
        return 0;
    }
    const uint zero = 0;
    mesher->max_faces = max_faces;
    mesher->edge_faces = 1;
    mesher->place = (float4) { 0, 0, 0, 1 };
    memset(mesher->drawn, 255, sizeof(mesher->drawn));
    memset(mesher->hides, 255, sizeof(mesher->hides));
    mesher->voxels = zox_gpu_storage_buffer(sizeof(uint), &zero);
    mesher->lights = zox_gpu_storage_buffer(sizeof(uint), &zero);
    mesher->command = zox_gpu_storage_buffer(sizeof(zox_gpu_mesh_command_reset), zox_gpu_mesh_command_reset);
    mesher->count = zox_gpu_storage_buffer_read(sizeof(uint), &zox_gpu_mesh_count_reset);
    mesher->vertices = zox_gpu_storage_buffer((size_t) max_faces * 4 * sizeof(float4), NULL);
    mesher->vertex_lights = zox_gpu_storage_buffer((size_t) max_faces * 4 * sizeof(uint), NULL);
    mesher->indices = zox_gpu_storage_buffer((size_t) max_faces * 6 * sizeof(uint), NULL);
    mesher->vertex_uvs = zox_gpu_storage_buffer((size_t) max_faces * 4 * sizeof(float2), NULL);
    mesher->vertex_colors = zox_gpu_storage_buffer((size_t) max_faces * 4 * sizeof(uint), NULL);
    return 1;
}

void gpu_mesher_dispose(GpuMesher* mesher) {
    if (mesher->program) {
        zox_gpu_dispose_program(mesher->program);
        zox_gpu_dispose_buffer(mesher->voxels);
        zox_gpu_dispose_buffer(mesher->lights);
        zox_gpu_dispose_buffer(mesher->command);
        zox_gpu_dispose_buffer(mesher->count);
        if (mesher->vao) {
            zox_gpu_dispose_vao(mesher->vao);
        }
        zox_gpu_dispose_buffer(mesher->vertices);
        zox_gpu_dispose_buffer(mesher->vertex_lights);
        zox_gpu_dispose_buffer(mesher->indices);
        zox_gpu_dispose_buffer(mesher->vertex_uvs);
        zox_gpu_dispose_buffer(mesher->vertex_colors);
        zox_gpu_dispose_buffer(mesher->scratch);
        zox_gpu_fence_dispose(mesher->fence);
    }
    memset(mesher, 0, sizeof(GpuMesher));
}

// a block's height in eighths, by block index - 1 (255 of them, BlockWaterLevel under 8: flowing water), 0 full
static inline void gpu_mesher_set_heights(GpuMesher* mesher, const byte* heights) {
    memset(mesher->heights, 0, sizeof(mesher->heights));
    for (int i = 0; i < 255; i++) {
        mesher->heights[i >> 3] |= (uint) (heights[i] & 15) << ((i & 7) * 4);
    }
}

// a chunk material's mesh: the voxels of block material (materials: get_block_materials' table) and what hides
//  their faces, as cpu sides (build_voxel_sides)
static inline void gpu_mesher_set_material(GpuMesher* mesher, const byte* materials, byte material) {
    memset(mesher->drawn, 0, sizeof(mesher->drawn));
    memset(mesher->hides, 0, sizeof(mesher->hides));
    for (int v = 1; v < 256; v++) {
        const uint bit = 1u << ((v - 1) & 31);
        if (materials[v] == material) {
            mesher->drawn[(v - 1) >> 5] |= bit;
        }
        if (block_material_hides(materials[v], material)) {
            mesher->hides[(v - 1) >> 5] |= bit;
        }
    }
}

// colored (a vox model): voxel v's colour colors[v - 1] (as ColorRGBs), materials (vox_material_table, NULL all solid):
//  only solid voxels darken corners (vox_lookup_solid)
static inline void gpu_mesher_set_colors(GpuMesher* mesher, const color_rgb* colors, int count, const byte* glows,
    int glows_count, const byte* materials)
{
    memset(mesher->palette, 0, sizeof(mesher->palette));
    memset(mesher->occludes, 0, sizeof(mesher->occludes));
    for (int v = 1; v < 256 && v <= count; v++) {
        const color_rgb c = colors[v - 1];
        const uint glow = v <= glows_count ? glows[v - 1] : 0;
        mesher->palette[v] = c.r | (c.g << 8) | (c.b << 16) | (glow << 24);
    }
    for (int v = 1; v < 256; v++) {
        if (!materials || materials[v] == zox_block_material_solid) {
            mesher->occludes[(v - 1) >> 5] |= 1u << ((v - 1) & 31);
        }
    }
    mesher->colored = 1;
    mesher->ambient = zox_ambient_occlusion;
}

// the cpu's face corners (voxel_face_vertices_n, blocks/dat/mesh.c), bit 0 x, 1 y, 2 z: a corner's uv is the
//  tilemap's at the cpu corner in the same place (uploaded once, made from the table on the first mesh)
uint zox_gpu_mesh_face_corners[24];
byte zox_gpu_mesh_face_corners_made = 0;

// textured: uvs a storage buffer of the tilemap's uvs (TilemapUVs: 24 float2 a block), each vertex gets its uv
static inline void gpu_mesher_set_uvs(GpuMesher* mesher, uint uvs) {
    if (!zox_gpu_mesh_face_corners_made) {
        for (byte i = 0; i < 24; i++) {
            const float3 c = voxel_face_vertices_n[i / 4][i % 4];
            zox_gpu_mesh_face_corners[i] = (c.x > 0.5f) | ((c.y > 0.5f) << 1) | ((c.z > 0.5f) << 2);
        }
        zox_gpu_mesh_face_corners_made = 1;
    }
    mesher->uvs = uvs;
    mesher->textured = uvs != 0;
    mesher->whole_texture = 0;
}

// a liquid's own texture: the same full-face uvs as the cpu mesher, not its block's tilemap tile
static inline void gpu_mesher_set_whole_texture(GpuMesher* mesher) {
    mesher->whole_texture = 1;
}

// meshes a chunk's grid at depth, the mesh stays on the gpu
//  - voxels: gpu_mesh_grid_bytes(depth) bytes, x then y then z, a voxel of border from the neighbours (smooth_grid's
//      layout, padded)
//  - present: bit OCTREE_INDEX set for each nearby chunk that has voxels (the middle's), a missing one is air
//  - lights (the same layout), lights_present and lighting light it, NULL leaves it unlit (full light)
void gpu_mesh_grid(GpuMesher* mesher, const byte* voxels, const byte* lights, byte depth, uint present, uint lights_present, const GpuMeshLighting* lighting) {
    zox_gpu_storage_write(mesher->command, 0, sizeof(zox_gpu_mesh_command_reset), zox_gpu_mesh_command_reset);
    zox_gpu_storage_write(mesher->count, 0, sizeof(uint), &zox_gpu_mesh_count_reset);
    const size_t cells = gpu_mesh_grid_bytes(depth);
    // whole new bytes (gl's glBufferData): writing into the buffer an earlier dispatch still reads made vulkan copy its
    //  old bytes to new memory first (~0.18ms a mesh, two 39KB grids), only to overwrite them
    uint upload = cells;
    if (present & voxel_border_present) memcpy(&upload, voxels + cells, sizeof(upload));
    zox_gpu_storage_upload(mesher->voxels, upload, voxels);
    const byte lit = lights && lighting;
    if (lit || (mesher->sided && lights)) {
        // or a model's sides (sided), and its bones after them (skinned)
        zox_gpu_storage_upload(mesher->lights, mesher->skinned || (lit && mesher->blocks) ? cells * 2 : cells, lights);
    }
    zox_gpu_compute_use(mesher->program);
    zox_gpu_compute_uniform_int(mesher->program, "depth", depth);
    zox_gpu_compute_uniform_uint(mesher->program, "max_faces", mesher->max_faces);
    zox_gpu_compute_uniform_int(mesher->program, "lit", lit);
    zox_gpu_compute_uniform_int(mesher->program, "edge_faces", mesher->edge_faces);
    zox_gpu_compute_uniform_uint(mesher->program, "present", present);
    zox_gpu_compute_uniform_uint(mesher->program, "lights_present", lights_present);
    zox_gpu_compute_uniform_uint(mesher->program, "light_stride", (uint) gpu_mesher_light_stride(mesher));
    zox_gpu_compute_uniform_uint(mesher->program, "blocks_offset", lit && mesher->blocks ? (uint) cells : 0);
    zox_gpu_compute_uniform_uint_array(mesher->program, "heights", mesher->heights, 32);
    zox_gpu_compute_uniform_uint_array(mesher->program, "drawn", mesher->drawn, 8);
    zox_gpu_compute_uniform_uint_array(mesher->program, "hides", mesher->hides, 8);
    zox_gpu_compute_uniform_int(mesher->program, "textured", mesher->textured);
    zox_gpu_compute_uniform_int(mesher->program, "whole_texture", mesher->whole_texture);
    if (mesher->whole_texture) {
        zox_gpu_compute_uniform_float2_array(mesher->program, "whole_uvs", &voxel_face_uvs[0][0], 24);
    }
    zox_gpu_compute_uniform_int(mesher->program, "colored", mesher->colored);
    zox_gpu_compute_uniform_int(mesher->program, "sided", mesher->sided);
    zox_gpu_compute_uniform_int(mesher->program, "greedy", mesher->greedy ? 1 : 0);
    zox_gpu_compute_uniform_int(mesher->program, "skinned", mesher->skinned);
    if (mesher->skinned) {
        zox_gpu_compute_uniform_uint(mesher->program, "bones_count", mesher->bones_count);
        zox_gpu_compute_uniform_uint_array(mesher->program, "parents", mesher->parents, 64);
    }
    if (mesher->colored) {
        zox_gpu_compute_uniform_uint_array(mesher->program, "palette", mesher->palette, 256);
        zox_gpu_compute_uniform_uint_array(mesher->program, "occludes", mesher->occludes, 8);
        zox_gpu_program_float4(mesher->program, "place", mesher->place);
        zox_gpu_compute_uniform_int(mesher->program, "ambient", mesher->ambient);
    }
    if (mesher->textured) {
        zox_gpu_compute_uniform_uint_array(mesher->program, "face_corners", zox_gpu_mesh_face_corners, 24);
    }
    if (lit) {
        zox_gpu_compute_uniform_uint(mesher->program, "darklight", lighting->darklight);
        zox_gpu_compute_uniform_uint(mesher->program, "sunlight", lighting->sunlight);
        zox_gpu_compute_uniform_uint_array(mesher->program, "solid", lighting->solid, 8);
        zox_gpu_compute_uniform_uint_array(mesher->program, "seals", lighting->seals, 8);
    }
    zox_gpu_storage_bind(0, mesher->voxels);
    zox_gpu_storage_bind(1, mesher->command);
    zox_gpu_storage_bind(8, mesher->count);
    zox_gpu_storage_bind(2, mesher->vertices);
    zox_gpu_storage_bind(3, mesher->indices);
    zox_gpu_storage_bind(4, mesher->lights);
    zox_gpu_storage_bind(5, mesher->vertex_lights);
    zox_gpu_storage_bind(6, mesher->uvs ? mesher->uvs : mesher->vertex_uvs);    // untextured: any buffer, unread
    zox_gpu_storage_bind(7, mesher->vertex_uvs);
    zox_gpu_storage_bind(9, mesher->vertex_colors ? mesher->vertex_colors : mesher->vertex_uvs);   // terrain's: unwritten
    const uint groups = (octree_size(depth) + zox_gpu_mesh_group_size - 1) / zox_gpu_mesh_group_size;
    if (mesher->greedy) {
        // each face's key (2 uints), then a bit a cell for each direction's slices
        const size_t bytes = gpu_mesh_greedy_bytes(depth);
        if (!mesher->scratch) {
            mesher->scratch = zox_gpu_storage_buffer(bytes, NULL);
            mesher->scratch_bytes = bytes;
        } else if (mesher->scratch_bytes < bytes) {
            zox_gpu_storage_upload(mesher->scratch, bytes, NULL);     // the same buffer, bigger
            mesher->scratch_bytes = bytes;
        }
        zox_gpu_storage_bind(10, mesher->scratch);
        zox_gpu_compute_dispatch(groups, groups, groups);   // its faces' keys, a voxel an invocation
        zox_gpu_compute_uniform_int(mesher->program, "greedy", 2);
        zox_gpu_compute_dispatch(groups, groups, 2);        // each row's runs: a row x, a slice y, a direction z
        zox_gpu_compute_uniform_int(mesher->program, "greedy", 3);
        zox_gpu_compute_dispatch(groups, groups, 2);        // each row's quads
    } else {
        zox_gpu_storage_bind(10, mesher->scratch ? mesher->scratch : mesher->vertex_uvs);  // unread
        zox_gpu_compute_dispatch(groups, groups, groups);
    }
    zox_gpu_compute_use(0);
    zox_gpu_fence_dispose(mesher->fence);
    mesher->fence = zox_gpu_fence();
}

// meshes a voxel octree alone (a model, no neighbours) at depth (its own, or lower for a lod), unlit, 1 on success
byte gpu_mesh_VoxelNode(GpuMesher* mesher, const VoxelNode* voxels, byte depth) {
    const int length = octree_size(depth) + 2;
    byte* grid = calloc(gpu_mesh_grid_bytes(depth), 1);
    if (!grid) {
        return 0;
    }
    octree_fill_grid(voxels, sizeof(VoxelNode), octree_type_offset_VoxelNode, 0, depth, int3_zero, (int3) { 1, 1, 1 },
        grid, length, 0);
    gpu_mesh_grid(mesher, grid, NULL, depth, 1u << OCTREE_INDEX(0, 0, 0), 0, NULL);
    free(grid);
    return 1;
}

// the faces the last mesh wanted, once the gpu's done with it (it never waits): 1 and faces set when it's read
//  - each mesh's count reads once, over max_faces it didn't all fit (gpu_mesher_grow)
byte gpu_mesher_counted(GpuMesher* mesher, uint* faces) {
    if (!mesher->fence || !zox_gpu_fence_done(mesher->fence)) {
        return 0;
    }
    zox_gpu_fence_dispose(mesher->fence);
    mesher->fence = 0;
    *faces = 0;
    zox_gpu_storage_read(mesher->count, 0, sizeof(uint), faces);
    return 1;
}

// room for faces and a quarter more if it has less, 1 when it grew: its mesh is gone, mesh it again
byte gpu_mesher_grow(GpuMesher* mesher, uint faces) {
    if (faces <= mesher->max_faces) {
        return 0;
    }
    mesher->max_faces = faces + faces / 4;
    zox_gpu_storage_upload(mesher->vertices, (size_t) mesher->max_faces * 4 * sizeof(float4), NULL);
    zox_gpu_storage_upload(mesher->vertex_lights, (size_t) mesher->max_faces * 4 * gpu_mesher_light_stride(mesher) * sizeof(uint), NULL);
    zox_gpu_storage_upload(mesher->indices, (size_t) mesher->max_faces * 6 * sizeof(uint), NULL);
    zox_gpu_storage_upload(mesher->vertex_uvs, (size_t) mesher->max_faces * 4 * sizeof(float2), NULL);
    if (mesher->vertex_colors) {
        zox_gpu_storage_upload(mesher->vertex_colors, (size_t) mesher->max_faces * 4 * sizeof(uint), NULL);
    }
    zox_gpu_storage_write(mesher->command, 0, sizeof(zox_gpu_mesh_command_reset), zox_gpu_mesh_command_reset);
    return 1;
}

// the faces the last mesh wrote (it waits for the gpu), at most max_faces
uint gpu_mesher_read_faces(GpuMesher* mesher) {
    uint indices = 0;
    zox_gpu_storage_read(mesher->command, 0, sizeof(uint), &indices);
    const uint faces = indices / 6;
    return faces < mesher->max_faces ? faces : mesher->max_faces;
}

// the draw program for gpu meshes, 0 without compute (dispose with zox_gpu_dispose_program)
uint gpu_mesh_draw_program() {
    if (!zox_gpu_compute_supported()) {
        return 0;
    }
    return zox_gpu_draw_program(zox_gpu_mesh_vertex_source, zox_gpu_mesh_fragment_source);
}

// draws the mesher's last mesh straight from its gpu buffers (call in a 3D render pass)
//  - position: the mesh's corner in the world, scale: a voxel's size, colors: the voxels' (voxel 1 is colors[0])
//  - light_mode: gpu_mesh_light_* (none for an unlit mesh)
void gpu_mesher_draw(GpuMesher* mesher, uint program, float4x4 camera_matrix, float3 position, float scale, const color_rgb* colors, int colors_count, byte light_mode) {
    if (!mesher->program || !program) {
        return;
    }
    if (!mesher->vao) {
        mesher->vao = zox_gpu_storage_mesh_vao(mesher->vertices, mesher->indices, 0, mesher->vertex_lights, 1, 0, 2, 0);
    }
    float4 palette[zox_gpu_mesh_colors_max];
    for (int i = 0; i < zox_gpu_mesh_colors_max; i++) {
        const color_rgb c = colors_count ? colors[i % colors_count] : (color_rgb) { 200, 200, 200 };
        palette[i] = (float4) { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1 };
    }
    zox_gpu_compute_use(program);
    zox_gpu_program_float4x4(program, "camera_matrix", camera_matrix);
    zox_gpu_program_float4(program, "transform", (float4) { position.x, position.y, position.z, scale });
    zox_gpu_program_float4_array(program, "colors", palette, zox_gpu_mesh_colors_max);
    zox_gpu_program_int(program, "light_mode", light_mode);
    zox_gpu_draw_indirect(mesher->vao, mesher->command);
    zox_gpu_compute_use(0);
}

#else

uint gpu_mesh_textured_program() { return 0; }
uint gpu_mesh_draw_program() { return 0; }
void gpu_mesher_draw(GpuMesher* mesher, uint program, float4x4 camera_matrix, float3 position, float scale, const color_rgb* colors, int colors_count, byte light_mode) { }
byte gpu_mesher_create(GpuMesher* mesher, uint max_faces) {
    (void) max_faces;
    memset(mesher, 0, sizeof(GpuMesher));
    return 0;
}
void gpu_mesher_dispose(GpuMesher* mesher) { memset(mesher, 0, sizeof(GpuMesher)); }
static inline void gpu_mesher_set_heights(GpuMesher* mesher, const byte* heights) { }
static inline void gpu_mesher_set_material(GpuMesher* mesher, const byte* materials, byte material) { }
static inline void gpu_mesher_set_uvs(GpuMesher* mesher, uint uvs) { }
static inline void gpu_mesher_set_whole_texture(GpuMesher* mesher) { }
static inline void gpu_mesher_set_colors(GpuMesher* mesher, const color_rgb* colors, int count, const byte* glows,
    int glows_count, const byte* materials) { }
void gpu_mesh_grid(GpuMesher* mesher, const byte* voxels, const byte* lights, byte depth, uint present, uint lights_present, const GpuMeshLighting* lighting) { }
byte gpu_mesh_VoxelNode(GpuMesher* mesher, const VoxelNode* voxels, byte depth) { return 0; }
uint gpu_mesher_read_faces(GpuMesher* mesher) { return 0; }
byte gpu_mesher_counted(GpuMesher* mesher, uint* faces) { return 0; }
byte gpu_mesher_grow(GpuMesher* mesher, uint faces) { return 0; }

#endif
