// tst: chunk_sides, faces between chunks are culled when the neighbor chunk is solid there
//  - a chunk's voxel grid at each render depth (sys/build_grid.c, as the meshes are built), its faces by its rule
//    (voxel_grid_shows), no window or rendering
//  - a neighbor chunk on each of the 6 sides, faces on the border are checked at every render depth,
//    as lod chunks draw their sides at a lower depth than their voxels
//  - the neighbor's face that touches the chunk decides it, never its far face
//  - cases:
//      - touching: neighbor solid where it touches, air on its far face -> no border faces
//      - hole: one air voxel where the neighbor touches -> one border face
//      - solid / air neighbor -> none / all border faces
//      - lod seams: neighbor with more detail (deeper tree), and with less detail
//      - inside: an air voxel in a chunk walled by solid neighbors -> exactly its 6 faces
//      - chunk_lod_toggle_side: a solid neighbour swapping lod hides its border; a generating one still leaves it open
//      - chunk_transition_queue: camera distance orders swaps, with queue age preventing distant starvation
//      - chunk_lod_mesh_plan: a prepared mesh's explicit border depths fix that toggle and can retain open generation
//      - chunk_lod_commit_oracle: old/prepared/first-reveal borders and the centre-only/early-rebuild antitheses
//      - chunk_mesh_commit: two ECS materials commit active/prepared meshes, including a same-lod neighbour revision
//      - an independent seeded blob: every interior/border face against direct voxel reads, not the grid's own rule
//      - actual build_textured_grid meshes: isolated cube 6, adjacent cubes 10, walled pocket 6, sealed solid 0;
//        each face's count, solid voxel, direction and four corners, with duplicate directions rejected
//  - run: bash bsh/tst.sh chunk_sides

#define zox_tst_sides_depth 3   // 8x8x8 chunks, small and fast

// what the neighbor looks like, in the direction it sits from the chunk
#define zox_tst_sides_solid 0
#define zox_tst_sides_air 1
#define zox_tst_sides_far_air 2      // air on the face away from the chunk
#define zox_tst_sides_touch_hole 3   // one air voxel on the face touching the chunk

static inline byte zox_tst_sides_is_air(byte shape, byte direction, byte3 p, int length) {
    const byte axis = direction >> 1;
    const byte positive = direction & 1;
    const int coordinate = axis == 0 ? p.x : (axis == 1 ? p.y : p.z);
    // the neighbor sits on the positive side: it touches the chunk with its 0 face
    const int touching = positive ? 0 : length - 1;
    const int far_position = positive ? length - 1 : 0;
    switch (shape) {
        case zox_tst_sides_air:
            return 1;
        case zox_tst_sides_far_air:
            return coordinate == far_position;
        case zox_tst_sides_touch_hole: {
            // the voxel in the middle of the touching face
            const int middle = length / 2;
            const int a = axis == 0 ? p.y : p.x;
            const int b = axis == 2 ? p.y : p.z;
            return coordinate == touching && a == middle && b == middle;
        }
        default:
            return 0;
    }
}

static inline void zox_tst_sides_fill(VoxelNode* node, byte depth, byte shape, byte direction) {
    create_VoxelNode(node);
    const int length = octree_size(depth);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte3 p = (byte3) { x, y, z };
        set_VoxelNode(node, depth, p, zox_tst_sides_is_air(shape, direction, p, length) ? 0 : 1);
    }
    // generated chunks are reduced, so solid areas are big nodes
    optimize_reduce_VoxelNode(node);
}

// the faces showing in a chunk at render depth, with neighbors[6] (NULL for none) drawn at their depths, all blocks
//  solid: a bit a direction for each voxel, x y z, into faces (octree_size(depth)^3 of them)
static inline void zox_tst_sides_faces(byte* faces, const VoxelNode* chunk, byte depth, const VoxelNode** neighbors,
    const byte* neighbor_depths)
{
    byte drawn[256], hides[256];
    memset(drawn, 1, sizeof(drawn));
    memset(hides, 1, sizeof(hides));
    drawn[0] = hides[0] = 0;
    byte* buffer = malloc(voxel_grid_cells(depth));
    voxel_grid grid;
    voxel_grid_fill(&grid, buffer, chunk, neighbors, neighbor_depths, depth, hides);
    const int length = octree_size(depth);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        faces[(x * length + y) * length + z] = voxel_grid_shows(&grid, length, voxel_grid_index(grid.length, x, y, z),
            x, y, z, drawn, hides);
    }
    free(grid.borders.samples);
    free(buffer);
}

// faces pointing in direction, on the chunk's border in that direction, at render depth
static inline int zox_tst_sides_border_faces(const byte* faces, byte depth, byte direction) {
    const int length = octree_size(depth);
    const byte axis = direction >> 1;
    const int edge = (direction & 1) ? length - 1 : 0;
    int count = 0;
    for (int a = 0; a < length; a++) for (int b = 0; b < length; b++) {
        int p[3];
        p[axis] = edge;
        p[axis == 0 ? 1 : 0] = a;
        p[axis == 2 ? 1 : 2] = b;
        count += (faces[(p[0] * length + p[1]) * length + p[2]] >> direction) & 1;
    }
    return count;
}

// all faces in the chunk, any direction, at render depth
static inline int zox_tst_sides_all_faces(const byte* faces, byte depth) {
    const int length = octree_size(depth);
    int count = 0;
    for (int i = 0; i < length * length * length; i++) {
        count += __builtin_popcount(faces[i]);
    }
    return count;
}

static const char* zox_tst_sides_direction_names[6] = { "left", "right", "down", "up", "back", "front" };
static const char* zox_tst_sides_shape_names[4] = { "solid", "air", "far air", "touch hole" };

// a solid chunk with one neighbor, checks its border faces toward it at every render depth
//  - expected faces at a depth: -1 = every border node, else that count
static inline void zox_tst_sides_case(
    byte shape,
    byte chunk_depth,
    byte neighbor_depth,
    int expected_faces)
{
    for (byte direction = 0; direction < 6; direction++) {
        VoxelNode chunk;
        zox_tst_sides_fill(&chunk, chunk_depth, zox_tst_sides_solid, direction);
        VoxelNode neighbor;
        zox_tst_sides_fill(&neighbor, neighbor_depth, shape, direction);
        const VoxelNode* neighbors[6] = { 0 };
        byte neighbor_depths[6] = { 0 };
        neighbors[direction] = &neighbor;
        neighbor_depths[direction] = neighbor_depth;
        for (byte depth = 0; depth <= chunk_depth; depth++) {
            const int length = octree_size(depth);
            int expected = expected_faces < 0 ? length * length : expected_faces;
            byte* all = malloc(length * length * length);
            zox_tst_sides_faces(all, &chunk, depth, neighbors, neighbor_depths);
            const int faces = zox_tst_sides_border_faces(all, depth, direction);
            free(all);
            zox_tst_check(faces == expected,
                "[%s] neighbor [%s] chunk depth [%i] neighbor depth [%i] render depth [%i]: [%i] border faces, expected [%i]",
                zox_tst_sides_direction_names[direction], zox_tst_sides_shape_names[shape],
                chunk_depth, neighbor_depth, depth, faces, expected);
        }
        collapse_VoxelNode(&neighbor);
        collapse_VoxelNode(&chunk);
    }
}

// an air voxel inside a chunk walled in by solid neighbors: only its 6 faces exist
static inline void zox_tst_sides_inside() {
    const byte depth = zox_tst_sides_depth;
    VoxelNode chunk;
    zox_tst_sides_fill(&chunk, depth, zox_tst_sides_solid, 0);
    const int middle = octree_size(depth) / 2;
    set_VoxelNode(&chunk, depth, (byte3) { middle, middle, middle }, 0);
    VoxelNode solid;
    zox_tst_sides_fill(&solid, depth, zox_tst_sides_solid, 0);
    const VoxelNode* neighbors[6];
    byte neighbor_depths[6];
    for (byte d = 0; d < 6; d++) {
        neighbors[d] = &solid;
        neighbor_depths[d] = depth;
    }
    const int length = octree_size(depth);
    byte* all = malloc(length * length * length);
    zox_tst_sides_faces(all, &chunk, depth, neighbors, neighbor_depths);
    const int faces = zox_tst_sides_all_faces(all, depth);
    free(all);
    zox_tst_check(faces == 6, "inside: [%i] faces around one air voxel in a walled chunk, expected [6]", faces);
    collapse_VoxelNode(&solid);
    collapse_VoxelNode(&chunk);
}

// independent all-face oracle: direct getv reads, no grid rule shared with the mesher; border-only tests missed interior culling
static inline void zox_tst_sides_interior() {
    const byte depth = 4;
    const int length = octree_size(depth);
    VoxelNode chunk;
    create_VoxelNode(&chunk);
    const float radius = length * 0.45f, centre = (length - 1) * 0.5f;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const float dx = x - centre, dy = y - centre, dz = z - centre;
        byte value = dx * dx + dy * dy + dz * dz <= radius * radius ? 1 : 0;
        if ((x * 7 + y * 13 + z * 5) % 11 == 0) value = 0;
        set_VoxelNode(&chunk, depth, (byte3) { x, y, z }, value);
    }
    optimize_reduce_VoxelNode(&chunk);
    byte drawn[256], hides[256];
    memset(drawn, 1, sizeof(drawn));
    memset(hides, 1, sizeof(hides));
    drawn[0] = hides[0] = 0;
    byte* buffer = malloc(voxel_grid_cells(depth));
    voxel_grid grid;
    const VoxelNode* neighbors[6] = { 0 };
    byte neighbor_depths[6] = { 0 };
    voxel_grid_fill(&grid, buffer, &chunk, neighbors, neighbor_depths, depth, hides);
    int wrong = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte voxel = getv_VoxelNode(&chunk, depth, (byte3) { x, y, z });
        byte expected = 0;
        if (voxel) {
            for (byte d = 0; d < 6; d++) {
                const int3 n = move_position((int3) { x, y, z }, d);
                if (n.x < 0 || n.y < 0 || n.z < 0 || n.x >= length || n.y >= length || n.z >= length) {
                    expected |= (d == direction_up) << d;
                } else {
                    expected |= !getv_VoxelNode(&chunk, depth, (byte3) { n.x, n.y, n.z }) << d;
                }
            }
        }
        const byte actual = voxel_grid_shows(&grid, length, voxel_grid_index(grid.length, x, y, z), x, y, z, drawn, hides);
        wrong += actual != expected;
    }
    zox_tst_check(!wrong, "interior: [%i] voxels' faces differ from direct voxel reads", wrong);
    free(grid.borders.samples);
    free(buffer);
    collapse_VoxelNode(&chunk);
}

#define zox_tst_sides_mesh_isolated 0
#define zox_tst_sides_mesh_adjacent 1
#define zox_tst_sides_mesh_pocket 2
#define zox_tst_sides_mesh_solid 3

// actual build_textured_grid output: expected count and every face's voxel, direction and four corners from direct reads
static inline void zox_tst_sides_mesh_case(byte shape) {
    const byte depth = 3;
    const int length = octree_size(depth);
    const byte neighbour_value = shape == zox_tst_sides_mesh_isolated || shape == zox_tst_sides_mesh_adjacent ? 0 : 1;
    VoxelNode chunk, neighbour;
    create_VoxelNode(&chunk);
    create_VoxelNode(&neighbour);
    neighbour.value = neighbour_value;
    if (shape == zox_tst_sides_mesh_isolated || shape == zox_tst_sides_mesh_adjacent) {
        set_VoxelNode(&chunk, depth, (byte3) { 2, 2, 2 }, 1);
        if (shape == zox_tst_sides_mesh_adjacent) {
            set_VoxelNode(&chunk, depth, (byte3) { 3, 2, 2 }, 1);
        }
    } else {
        for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
            set_VoxelNode(&chunk, depth, (byte3) { x, y, z }, 1);
        }
        if (shape == zox_tst_sides_mesh_pocket) {
            set_VoxelNode(&chunk, depth, (byte3) { 4, 4, 4 }, 0);
        }
    }
    optimize_reduce_VoxelNode(&chunk);
    const VoxelNode* neighbors[6];
    byte neighbor_depths[6];
    for (byte d = 0; d < 6; d++) {
        neighbors[d] = &neighbour;
        neighbor_depths[d] = depth;
    }
    byte drawn[256], hides[256], heights[255] = { 0 };
    memset(drawn, 1, sizeof(drawn));
    memset(hides, 1, sizeof(hides));
    drawn[0] = hides[0] = 0;
    byte* buffer = malloc(voxel_grid_cells(depth));
    voxel_grid grid;
    voxel_grid_fill(&grid, buffer, &chunk, neighbors, neighbor_depths, depth, hides);
    mesh_uvs_build_data mesh = {
        .indicies = create_int_array_d(initial_dynamic_array_size),
        .vertices = create_float3_array_d(initial_dynamic_array_size),
        .uvs = create_float2_array_d(initial_dynamic_array_size),
        .color_rgbs = create_color_array_d(initial_dynamic_array_size)
    };
    terrain_build_data data = { .whole_texture = 1, .heights = heights, .mesh_data = &mesh };
    build_textured_grid(&grid, data, depth, length, drawn, hides);
    byte expected[512] = { 0 }, actual[512] = { 0 };
    int expected_count = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        if (!getv_VoxelNode(&chunk, depth, (byte3) { x, y, z })) {
            continue;
        }
        for (byte d = 0; d < 6; d++) {
            const int3 n = move_position((int3) { x, y, z }, d);
            const byte outside = n.x < 0 || n.y < 0 || n.z < 0 || n.x >= length || n.y >= length || n.z >= length;
            const byte other = outside ? neighbour_value : getv_VoxelNode(&chunk, depth, (byte3) { n.x, n.y, n.z });
            const byte show = !other;
            expected[(x * length + y) * length + z] |= show << d;
            expected_count += show;
        }
    }
    int unplaced = 0, repeated = 0;
    for (int f = 0; f + 4 <= mesh.vertices->size; f += 4) {
        byte found = 0;
        for (byte d = 0; d < 6 && !found; d++) {
            const float3 first = mesh.vertices->data[f];
            const int3 v = {
                (int) roundf(first.x - voxel_face_vertices_n[d][0].x),
                (int) roundf(first.y - voxel_face_vertices_n[d][0].y),
                (int) roundf(first.z - voxel_face_vertices_n[d][0].z)
            };
            byte fits = v.x >= 0 && v.y >= 0 && v.z >= 0 && v.x < length && v.y < length && v.z < length;
            if (fits) {
                fits = getv_VoxelNode(&chunk, depth, (byte3) { v.x, v.y, v.z }) != 0;
            }
            for (byte k = 0; k < 4 && fits; k++) {
                const float3 at = mesh.vertices->data[f + k];
                fits = fabsf(at.x - (v.x + voxel_face_vertices_n[d][k].x)) < 0.0001f &&
                    fabsf(at.y - (v.y + voxel_face_vertices_n[d][k].y)) < 0.0001f &&
                    fabsf(at.z - (v.z + voxel_face_vertices_n[d][k].z)) < 0.0001f;
            }
            if (fits) {
                const int at = (v.x * length + v.y) * length + v.z;
                repeated |= (actual[at] >> d) & 1;
                actual[at] |= 1 << d;
                found = 1;
            }
        }
        unplaced += !found;
    }
    int wrong = 0;
    for (int i = 0; i < length * length * length; i++) {
        if (actual[i] != expected[i] && wrong < 4) {
            zox_log("[tst] mesh shape [%i] voxel [%ix%ix%i]: expected faces [%i], actual [%i]", shape,
                i / (length * length), (i / length) % length, i % length, expected[i], actual[i]);
        }
        wrong += actual[i] != expected[i];
    }
    zox_tst_check(mesh.vertices->size / 4 == expected_count, "mesh shape [%i]: [%i] faces, expected [%i]",
        shape, mesh.vertices->size / 4, expected_count);
    zox_tst_check(mesh.indicies->size / 6 == expected_count, "mesh shape [%i]: index count isn't its faces", shape);
    zox_tst_check(!unplaced && !repeated, "mesh shape [%i]: unplaced [%i], repeated directions [%i]", shape, unplaced, repeated);
    zox_tst_check(!wrong, "mesh shape [%i]: [%i] voxels have wrong face directions or corners", shape, wrong);
    dispose_int_array_d(mesh.indicies);
    dispose_float3_array_d(mesh.vertices);
    dispose_float2_array_d(mesh.uvs);
    dispose_color_array_d(mesh.color_rgbs);
    free(grid.borders.samples);
    free(buffer);
    collapse_VoxelNode(&neighbour);
    collapse_VoxelNode(&chunk);
}

static inline void zox_tst_sides_finer_patches() {
    const byte coarse = 3, fine = 4;
    const int size = octree_size(coarse);
    for (byte d = 0; d < 6; d++) {
        VoxelNode chunk, neighbour;
        zox_tst_sides_fill(&chunk, coarse, zox_tst_sides_solid, d);
        create_VoxelNode(&neighbour);
        const int fine_size = octree_size(fine);
        for (int x = 0; x < fine_size; x++) for (int y = 0; y < fine_size; y++) for (int z = 0; z < fine_size; z++) {
            const byte value = (x * 7 + y * 13 + z * 5) % 5 != 0;
            set_VoxelNode(&neighbour, fine, (byte3) { x, y, z }, value);
        }
        optimize_reduce_VoxelNode(&neighbour);
        const VoxelNode* neighbors[6] = { 0 };
        byte neighbor_depths[6] = { 0 };
        neighbors[d] = &neighbour;
        neighbor_depths[d] = fine;
        byte* faces = malloc(size * size * size);
        zox_tst_sides_faces(faces, &chunk, coarse, neighbors, neighbor_depths);
        const byte axis = d / 2, positive = d & 1, a = axis == 0 ? 1 : 0, b = axis == 2 ? 1 : 2;
        int wrong = 0;
        for (int u = 0; u < size; u++) for (int v = 0; v < size; v++) {
            int p[3] = { 0 };
            p[axis] = positive ? size - 1 : 0;
            p[a] = u;
            p[b] = v;
            byte expected = 0;
            for (int du = 0; du < 2; du++) for (int dv = 0; dv < 2; dv++) {
                int touching[3];
                touching[axis] = positive ? 0 : fine_size - 1;
                touching[a] = 2 * u + du;
                touching[b] = 2 * v + dv;
                expected |= !getv_VoxelNode(&neighbour, fine, (byte3) { touching[0], touching[1], touching[2] });
            }
            const byte actual = (faces[(p[0] * size + p[1]) * size + p[2]] >> d) & 1;
            wrong += actual != expected;
        }
        zox_tst_check(!wrong, "fine patches direction [%i]: [%i] border cells differ from touching fine voxels", d, wrong);
        free(faces);
        collapse_VoxelNode(&neighbour);
        collapse_VoxelNode(&chunk);
    }
}

byte zox_tst_chunk_sides_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_chunk_sides_check(ecs* world) {
    (void) world;
    const byte depth = zox_tst_sides_depth;
    // same detail on both sides
    zox_tst_sides_case(zox_tst_sides_solid, depth, depth, 0);
    zox_tst_sides_case(zox_tst_sides_air, depth, depth, -1);
    zox_tst_sides_case(zox_tst_sides_far_air, depth, depth, 0);
    zox_tst_sides_case(zox_tst_sides_touch_hole, depth, depth, 1);
    // lod seam: a solid neighbour hides the whole touching face at either depth
    zox_tst_sides_case(zox_tst_sides_solid, depth - 1, depth, 0);
    zox_tst_sides_case(zox_tst_sides_solid, depth, depth - 1, 0);
    // lod seam: the neighbor has more detail than the chunk
    zox_tst_sides_case(zox_tst_sides_far_air, depth - 1, depth, 0);
    zox_tst_sides_case(zox_tst_sides_touch_hole, depth - 1, depth, 1);
    // lod seam: the neighbor has less detail, its one air voxel covers 2x2 of the chunk's
    zox_tst_sides_case(zox_tst_sides_far_air, depth, depth - 1, 0);
    zox_tst_sides_inside();
    zox_tst_sides_interior();
    zox_tst_sides_finer_patches();
    for (byte shape = 0; shape < 4; shape++) {
        zox_tst_sides_mesh_case(shape);
    }
}

byte zox_tst_chunk_lod_faces_ready(ecs* world) {
    (void) world;
    return 1;
}

// each direction's lower-detail solid chunk beside a reduced higher-detail neighbour with one air voxel at tile (1,0):
// exactly one detailed-size quad at that opening; depth pairs 3→4, 4→5 and 0→5 cover equal steps and a larger gap
void zox_tst_chunk_lod_faces_check(ecs* world) {
    (void) world;
    const byte depth_pairs[][2] = { { 3, 4 }, { 4, 5 }, { 0, 5 } };
    VoxelNode solid;
    create_VoxelNode(&solid);
    solid.value = 1;
    for (byte test = 0; test < sizeof(depth_pairs) / sizeof(depth_pairs[0]); test++) {
    const byte depth = depth_pairs[test][0], fine_depth = depth_pairs[test][1];
    const int length = octree_size(depth), fine_length = octree_size(fine_depth);
    byte drawn[256], hides[256], heights[255] = { 0 };
    memset(drawn, 1, sizeof(drawn));
    memset(hides, 1, sizeof(hides));
    drawn[0] = hides[0] = 0;
    for (byte d = 0; d < 6; d++) {
        const byte axis = d / 2, positive = d & 1, a = axis == 0 ? 1 : 0, b = axis == 2 ? 1 : 2;
        VoxelNode chunk, fine;
        create_VoxelNode(&chunk);
        create_VoxelNode(&fine);
        for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
            set_VoxelNode(&chunk, depth, (byte3) { x, y, z }, 1);
        }
        for (int x = 0; x < fine_length; x++) for (int y = 0; y < fine_length; y++) for (int z = 0; z < fine_length; z++) {
            set_VoxelNode(&fine, fine_depth, (byte3) { x, y, z }, 1);
        }
        int air[3] = { 0, 0, 0 };
        air[axis] = positive ? 0 : fine_length - 1;
        air[a] = 1;
        set_VoxelNode(&fine, fine_depth, (byte3) { air[0], air[1], air[2] }, 0);
        optimize_reduce_VoxelNode(&chunk);
        optimize_reduce_VoxelNode(&fine);
        int parent_position[3] = { 0, 0, 0 };
        parent_position[axis] = positive ? 0 : length - 1;
        const VoxelNode* mixed = get_VoxelNode(&fine, depth,
            (byte3) { parent_position[0], parent_position[1], parent_position[2] });
        zox_tst_check(mixed && has_children_VoxelNode(mixed) && mixed->value == 1,
            "[%s] reduced mixed parent lost its solid value or children", zox_tst_sides_direction_names[d]);
        const VoxelNode* neighbors[6] = { &solid, &solid, &solid, &solid, &solid, &solid };
        byte neighbor_depths[6] = { depth, depth, depth, depth, depth, depth };
        neighbors[d] = &fine;
        neighbor_depths[d] = fine_depth;
        byte* buffer = malloc(voxel_grid_cells(depth));
        voxel_grid grid;
        voxel_grid_fill(&grid, buffer, &chunk, neighbors, neighbor_depths, depth, hides);
        mesh_uvs_build_data mesh = {
            .indicies = create_int_array_d(initial_dynamic_array_size),
            .vertices = create_float3_array_d(initial_dynamic_array_size),
            .uvs = create_float2_array_d(initial_dynamic_array_size),
            .color_rgbs = create_color_array_d(initial_dynamic_array_size)
        };
        terrain_build_data data = { .whole_texture = 1, .heights = heights, .mesh_data = &mesh };
        build_textured_grid(&grid, data, depth, length, drawn, hides);
        const float detail_scale = 1.0f / (1 << (fine_depth - depth));
        zox_tst_check(mesh.vertices->size == 4 && mesh.indicies->size == 6,
            "[%s] one opening needs one quad, got [%i] vertices and [%i] indices", zox_tst_sides_direction_names[d],
            mesh.vertices->size, mesh.indicies->size);
        if (mesh.vertices->size == 4) {
            for (byte k = 0; k < 4; k++) {
                const float3 corner = voxel_face_vertices_n[d][k];
                float expected[3];
                expected[axis] = positive ? length : 0;
                expected[a] = (1 + (axis == 0 ? corner.y : corner.x)) * detail_scale;
                expected[b] = (axis == 2 ? corner.y : corner.z) * detail_scale;
                const float3 vertex = mesh.vertices->data[k];
                zox_tst_check(fabsf(vertex.x - expected[0]) < 0.0001f && fabsf(vertex.y - expected[1]) < 0.0001f &&
                    fabsf(vertex.z - expected[2]) < 0.0001f, "[%s] corner [%i] landed at [%f %f %f], expected [%f %f %f]",
                    zox_tst_sides_direction_names[d], k, vertex.x, vertex.y, vertex.z, expected[0], expected[1], expected[2]);
            }
        }
        dispose_int_array_d(mesh.indicies);
        dispose_float3_array_d(mesh.vertices);
        dispose_float2_array_d(mesh.uvs);
        dispose_color_array_d(mesh.color_rgbs);
        free(grid.borders.samples);
        free(buffer);
        collapse_VoxelNode(&fine);
        collapse_VoxelNode(&chunk);
    }
    }
    collapse_VoxelNode(&solid);
}

entity zox_tst_neighbor_parent = 0;
entity zox_tst_neighbor_chunks[2] = { 0 };
entity zox_tst_neighbor_meshes[2] = { 0 };
byte zox_tst_neighbor_stage = 0;

byte zox_tst_neighbor_rebuild_ready(ecs* world) {
    if (!zox_tst_neighbor_stage) {
        zox_tst_neighbor_parent = zox_new();
        zox_set(zox_tst_neighbor_parent, ChunkLinks, { .value = create_int3_hashmap(4) });
        for (byte i = 0; i < 2; i++) {
            const entity chunk = zox_new();
            zox_tst_neighbor_chunks[i] = chunk;
            zox_add(chunk, Chunk3);
            zox_setv(chunk, ChunkPosition, ((int3) { i, 0, 0 }));
            zox_setv(chunk, ChunkNeighbors, { 0 });
            zox_set_parent(world, chunk, zox_tst_neighbor_parent);
            const entity material = zox_new();
            zox_add(material, ChunkMaterial);
            zox_set_parent(world, material, chunk);
            const entity mesh = zox_new();
            zox_tst_neighbor_meshes[i] = mesh;
            zox_add(mesh, ChunkMesh);
            zox_set_parent(world, mesh, material);
            int3_hashmap_add(zox_get_mut(zox_tst_neighbor_parent, ChunkLinks)->value, (int3) { i, 0, 0 }, chunk);
        }
        zox_add(zox_tst_neighbor_chunks[1], FindNeighbors);
        zox_tst_neighbor_stage = 1;
        return 0;
    }
    return !zox_has(zox_tst_neighbor_chunks[1], FindNeighbors);
}

void zox_tst_neighbor_rebuild_check(ecs* world) {
    const ChunkNeighbors* linked = zox_get(zox_tst_neighbor_chunks[1], ChunkNeighbors);
    zox_tst_check(linked->value[direction_left] == zox_tst_neighbor_chunks[0], "the new chunk did not find its neighbour");
    for (byte i = 0; i < 2; i++) {
        zox_tst_check(zox_has(zox_tst_neighbor_meshes[i], BuildMesh),
            "chunk [%i] was not rebuilt after its neighbour linked", i);
    }
    zox_delete(zox_tst_neighbor_parent);
}

int zox_tst_lod_toggle_faces = 0;
int zox_tst_lod_generate_faces = 0;
int zox_tst_lod_planned_toggle_faces = 0;
int zox_tst_lod_planned_generate_faces = 0;
byte zox_tst_lod_use_plan = 0;
entity zox_tst_lod_chunk = 0, zox_tst_lod_neighbor = 0, zox_tst_lod_material = 0;
entity zox_tst_lod_side_mesh = 0, zox_tst_lod_old = 0, zox_tst_lod_neighbor_material = 0, zox_tst_lod_neighbor_old = 0;
byte zox_tst_lod_stage = 0;

static int zox_tst_lod_side_faces(ecs* world, entity chunk, entity mesh, byte depth) {
    byte drawn[256], hides[256];
    memset(drawn, 1, sizeof(drawn));
    memset(hides, 1, sizeof(hides));
    drawn[0] = hides[0] = 0;
    byte* buffer = malloc(voxel_grid_cells(depth));
    voxel_grid grid;
    chunk_voxel_grid(world, chunk, mesh, depth, hides, buffer, &grid);
    const int length = octree_size(depth);
    int faces = 0;
    for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const int x = length - 1;
        faces += (voxel_grid_shows(&grid, length, voxel_grid_index(grid.length, x, y, z), x, y, z, drawn, hides) >>
            direction_right) & 1;
    }
    free(grid.borders.samples);
    free(buffer);
    return faces;
}

byte zox_tst_lod_toggle_side_ready(ecs* world) {
    const byte depth = zox_tst_sides_depth;
    if (zox_tst_lod_stage) {
        zox_tst_lod_toggle_faces = zox_tst_lod_side_faces(world, zox_tst_lod_chunk, 0, depth);
        if (zox_tst_lod_use_plan) {
            zox_tst_lod_planned_toggle_faces = zox_tst_lod_side_faces(world, zox_tst_lod_chunk, zox_tst_lod_side_mesh, depth);
        }
        zox_setv(zox_tst_lod_neighbor, ChunkLodDirty, zox_chunk_lod_dirty_generate);
        zox_tst_lod_generate_faces = zox_tst_lod_side_faces(world, zox_tst_lod_chunk, 0, depth);
        if (zox_tst_lod_use_plan) {
            zox_get_mut(zox_tst_lod_side_mesh, MeshBorderDepths)->value[direction_right] = chunk_side_open;
            zox_tst_lod_planned_generate_faces = zox_tst_lod_side_faces(world, zox_tst_lod_chunk, zox_tst_lod_side_mesh, depth);
        }
        zox_delete(zox_tst_lod_neighbor_old);
        zox_delete(zox_tst_lod_neighbor_material);
        zox_delete(zox_tst_lod_old);
        zox_delete(zox_tst_lod_side_mesh);
        zox_delete(zox_tst_lod_material);
        zox_delete(zox_tst_lod_chunk);
        zox_delete(zox_tst_lod_neighbor);
        return 1;
    }
    zox_tst_lod_stage = 1;
    const entity chunk = zox_tst_lod_chunk = zox_new();
    const entity neighbor = zox_tst_lod_neighbor = zox_new();
    const entity material = zox_tst_lod_material = zox_new();
    zox_add(material, ChunkMaterial);
    zox_set_parent(world, material, chunk);
    const entity mesh = zox_tst_lod_side_mesh = zox_new();
    zox_add(mesh, ChunkMesh);
    zox_add(mesh, Disabled);
    if (zox_tst_lod_use_plan) {
        MeshBorderDepths planned;
        for (byte d = 0; d < 6; d++) planned.value[d] = depth;
        zox_set_data(mesh, MeshBorderDepths, planned);
    }
    zox_set_parent(world, mesh, material);
    const entity old = zox_tst_lod_old = zox_new();
    zox_add(old, ChunkMesh);
    zox_set_parent(world, old, material);
    zox_setv(old, RenderDepth, depth - 1);
    zox_setv(chunk, RenderDepth, depth);
    zox_set(chunk, VoxelNode, { .value = 1 });
    zox_set(neighbor, VoxelNode, { .value = 1 });
    zox_setv(chunk, NodeDepth, depth);
    zox_setv(neighbor, NodeDepth, depth);
    zox_setv(neighbor, RenderDepth, depth);
    const entity neighbor_material = zox_tst_lod_neighbor_material = zox_new();
    zox_add(neighbor_material, ChunkMaterial);
    zox_set_parent(world, neighbor_material, neighbor);
    const entity neighbor_old = zox_tst_lod_neighbor_old = zox_new();
    zox_add(neighbor_old, ChunkMesh);
    zox_set_parent(world, neighbor_old, neighbor_material);
    zox_setv(neighbor_old, RenderDepth, depth - 1);
    zox_setv(chunk, VoxelNodeLock, 0);
    zox_setv(neighbor, VoxelNodeLock, 0);
    zox_set(chunk, ChunkNeighbors, { 0 });
    zox_get_mut(chunk, ChunkNeighbors)->value[direction_right] = neighbor;
    zox_setv(neighbor, ChunkLodDirty, zox_chunk_lod_dirty_toggle);
    return 0;
}

void zox_tst_lod_toggle_side_check(ecs* world) {
    (void) world;
    const int side = octree_size(zox_tst_sides_depth) * octree_size(zox_tst_sides_depth);
    zox_tst_check(!zox_tst_lod_toggle_faces, "solid LOD-toggle neighbour emitted [%i] internal faces", zox_tst_lod_toggle_faces);
    zox_tst_check(zox_tst_lod_generate_faces == side, "generating neighbour emitted [%i] open-border faces, expected [%i]",
        zox_tst_lod_generate_faces, side);
}

byte zox_tst_lod_mesh_plan_ready(ecs* world) {
    zox_tst_lod_use_plan = 1;
    return zox_tst_lod_toggle_side_ready(world);
}

void zox_tst_lod_mesh_plan_check(ecs* world) {
    (void) world;
    const int side = octree_size(zox_tst_sides_depth) * octree_size(zox_tst_sides_depth);
    zox_tst_check(zox_tst_lod_toggle_faces == side, "unplanned LOD-toggle antithesis emitted [%i] faces, expected [%i]",
        zox_tst_lod_toggle_faces, side);
    zox_tst_check(!zox_tst_lod_planned_toggle_faces, "planned solid LOD-toggle neighbour emitted [%i] internal faces",
        zox_tst_lod_planned_toggle_faces);
    zox_tst_check(zox_tst_lod_generate_faces == side, "unplanned generating neighbour emitted [%i] faces, expected [%i]",
        zox_tst_lod_generate_faces, side);
    zox_tst_check(zox_tst_lod_planned_generate_faces == side, "planned generating neighbour emitted [%i] faces, expected [%i]",
        zox_tst_lod_planned_generate_faces, side);
}

// Data-level acceptance for an atomic transition: a solid neighbour's old and prepared border revisions, with the
// centre on its right. Explicit depths isolate the geometry a transition must commit; the ECS lifecycle remains covered
// by chunk_lod_toggle_side and the temporal tests.
static int zox_tst_lod_commit_border(const VoxelNode* solid, const VoxelNode* centre, byte depth, byte centre_depth) {
    const VoxelNode* neighbors[6] = { 0 };
    byte neighbor_depths[6] = { 0 };
    neighbors[direction_right] = centre;
    neighbor_depths[direction_right] = centre_depth;
    const int size = octree_size(depth);
    byte* faces = malloc(size * size * size);
    zox_tst_sides_faces(faces, solid, depth, neighbors, neighbor_depths);
    const int count = zox_tst_sides_border_faces(faces, depth, direction_right);
    free(faces);
    return count;
}

byte zox_tst_lod_commit_oracle_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_lod_commit_oracle_check(ecs* world) {
    (void) world;
    const byte depth_pairs[][2] = { { 3, 4 }, { 4, 5 }, { 0, 5 } };
    VoxelNode solid;
    create_VoxelNode(&solid);
    solid.value = 1;
    for (byte test = 0; test < sizeof(depth_pairs) / sizeof(depth_pairs[0]); test++) {
        const byte old_depth = depth_pairs[test][0], new_depth = depth_pairs[test][1];
        const int side = octree_size(old_depth) * octree_size(old_depth);
        VoxelNode centre;
        zox_tst_sides_fill(&centre, new_depth, zox_tst_sides_solid, direction_right);
        // The old coarse node draws solid; refinement exposes one fine opening on its left border.
        set_VoxelNode(&centre, new_depth, (byte3) { 0, 1, 0 }, 0);
        optimize_reduce_VoxelNode(&centre);
        const int old_faces = zox_tst_lod_commit_border(&solid, &centre, old_depth, old_depth);
        const int prepared = zox_tst_lod_commit_border(&solid, &centre, old_depth, new_depth);
        const int open = zox_tst_lod_commit_border(&solid, &centre, old_depth, chunk_side_open);
        const int first = zox_tst_lod_commit_border(&solid, &solid, old_depth, new_depth);
        zox_tst_check(!old_faces, "[%i -> %i] old active set emitted [%i] internal faces", old_depth, new_depth, old_faces);
        zox_tst_check(prepared == 1, "[%i -> %i] prepared border emitted [%i] faces at one opening, expected [1]",
            old_depth, new_depth, prepared);
        zox_tst_check(open == side, "[%i -> %i] open border emitted [%i] faces, expected [%i]",
            old_depth, new_depth, open, side);
        zox_tst_check(!first, "[%i -> %i] first solid mesh's prepared neighbour emitted [%i] internal faces",
            old_depth, new_depth, first);
        zox_tst_check(old_faces != prepared, "[%i -> %i] centre-only antithesis is indistinguishable from the prepared border",
            old_depth, new_depth);
        zox_tst_check(open != old_faces, "[%i -> %i] early visible-rebuild antithesis is indistinguishable from the old border",
            old_depth, new_depth);
        zox_tst_check(open != first, "[%i -> %i] first-reveal centre-only antithesis is indistinguishable from its prepared border",
            old_depth, new_depth);
        collapse_VoxelNode(&centre);
    }
    collapse_VoxelNode(&solid);
}

// ECS acceptance for a two-material commit: the centre changes 3 -> 4, its neighbour replaces its visible border with
// another depth-3 mesh. The intermediate centre-only state is the intentional antithesis, never a valid final state.
entity zox_tst_commit_chunks[2], zox_tst_commit_materials[2];
entity zox_tst_commit_old[2], zox_tst_commit_prepared[2];
entity zox_tst_commit_outside_chunk, zox_tst_commit_outside_material, zox_tst_commit_outside_mesh;
entity zox_tst_commit_reused;
uint zox_tst_commit_revisions[2];
byte zox_tst_commit_stage = 0;
extern byte zox_lighting;

static void zox_tst_commit_show(ecs* world, byte i) {
    if (i) {
        const byte lighting = zox_lighting;
        zox_lighting = 0;
        const byte settled = chunk_material_transition(world, zox_tst_commit_chunks[i], zox_tst_commit_materials[i], 3, 0);
        zox_lighting = lighting;
        zox_tst_check(settled, "the same-lod prepared neighbour was not ready to commit");
        return;
    }
    zox_unlink(world, zox_tst_commit_materials[i], PreparingMesh, zox_tst_commit_prepared[i]);
    chunk_mesh_show(world, zox_tst_commit_materials[i], zox_tst_commit_prepared[i]);
}

static byte zox_tst_commit_shown(ecs* world, byte i, entity expected) {
    return zox_get_link(world, zox_tst_commit_materials[i], ActiveMesh) == expected && !zox_has(expected, Disabled);
}

byte zox_tst_mesh_commit_ready(ecs* world) {
    if (zox_tst_commit_stage == 0) {
        for (byte i = 0; i < 2; i++) {
            const entity chunk = zox_tst_commit_chunks[i] = zox_new();
            zox_add(chunk, Chunk3);
            zox_setv(chunk, NodeDepth, 4);
            zox_setv(chunk, RenderDepth, i ? 3 : 4);
            zox_set(chunk, ChunkNeighbors, { 0 });
            const entity material = zox_tst_commit_materials[i] = zox_new();
            zox_add(material, ChunkMaterial);
            zox_set_parent(world, material, chunk);
            const entity old = zox_tst_commit_old[i] = zox_new();
            const entity prepared = zox_tst_commit_prepared[i] = zox_new();
            zox_add(old, ChunkMesh);
            zox_add(prepared, ChunkMesh);
            zox_add(prepared, MeshBuilt);
            zox_setv(old, RenderDepth, 3);
            zox_setv(prepared, RenderDepth, i ? 3 : 4);
            zox_add(prepared, Disabled);
            zox_set_parent(world, old, material);
            zox_set_parent(world, prepared, material);
            zox_link(world, material, ActiveMesh, old);
            zox_link(world, material, PreparingMesh, prepared);
        }
        zox_get_mut(zox_tst_commit_chunks[0], ChunkNeighbors)->value[direction_right] = zox_tst_commit_chunks[1];
        zox_get_mut(zox_tst_commit_chunks[1], ChunkNeighbors)->value[direction_left] = zox_tst_commit_chunks[0];
        zox_setv(zox_tst_commit_chunks[0], ChunkLodDirty, zox_chunk_lod_dirty_toggle);
        zox_setv(zox_tst_commit_chunks[0], GenerateChunk, 0);
        zox_tst_commit_outside_chunk = zox_new();
        zox_add(zox_tst_commit_outside_chunk, Chunk3);
        zox_setv(zox_tst_commit_outside_chunk, NodeDepth, 4);
        zox_set(zox_tst_commit_outside_chunk, ChunkNeighbors, { 0 });
        zox_setv(zox_tst_commit_outside_chunk, RenderDepth, 4);
        zox_setv(zox_tst_commit_outside_chunk, ChunkLodDirty, zox_chunk_lod_dirty_toggle);
        // Exclude this control from the engine's transition system; its old mesh stays visible at depth 2.
        zox_setv(zox_tst_commit_outside_chunk, GenerateChunk, 0);
        zox_tst_commit_outside_material = zox_new();
        zox_add(zox_tst_commit_outside_material, ChunkMaterial);
        zox_set_parent(world, zox_tst_commit_outside_material, zox_tst_commit_outside_chunk);
        zox_tst_commit_outside_mesh = zox_new();
        zox_add(zox_tst_commit_outside_mesh, ChunkMesh);
        zox_setv(zox_tst_commit_outside_mesh, RenderDepth, 2);
        zox_set_parent(world, zox_tst_commit_outside_mesh, zox_tst_commit_outside_material);
        zox_link(world, zox_tst_commit_outside_material, ActiveMesh, zox_tst_commit_outside_mesh);
        zox_get_mut(zox_tst_commit_chunks[1], ChunkNeighbors)->value[direction_right] = zox_tst_commit_outside_chunk;
        zox_get_mut(zox_tst_commit_outside_chunk, ChunkNeighbors)->value[direction_left] = zox_tst_commit_chunks[1];
        zox_tst_commit_stage = 1;
        return 0;
    }
    if (zox_tst_commit_stage == 1) {
        zox_tst_check(zox_tst_commit_shown(world, 0, zox_tst_commit_old[0]) &&
            zox_tst_commit_shown(world, 1, zox_tst_commit_old[1]), "the old active set was not intact before commit");
        const byte depths[2] = { 4, 3 };
        zox_tst_check(chunk_mesh_prepare(world, zox_tst_commit_chunks[0], zox_tst_commit_materials[0], 4,
            zox_tst_commit_chunks, depths, 2) == zox_tst_commit_prepared[0] &&
            chunk_mesh_prepare(world, zox_tst_commit_chunks[1], zox_tst_commit_materials[1], 3,
            zox_tst_commit_chunks, depths, 2) == zox_tst_commit_prepared[1], "could not prepare the two-chunk revisions");
        zox_tst_commit_stage = 2;
        return 0;
    }
    if (zox_tst_commit_stage == 2) {
        const byte has_plans = zox_has(zox_tst_commit_prepared[0], MeshBorderDepths) &&
            zox_has(zox_tst_commit_prepared[1], MeshBorderDepths);
        zox_tst_check(has_plans, "the prepared meshes did not receive their border plans");
        zox_tst_check(zox_has(zox_tst_commit_prepared[0], BuildMesh) && zox_has(zox_tst_commit_prepared[1], BuildMesh) &&
            !zox_has(zox_tst_commit_old[0], BuildMesh) && !zox_has(zox_tst_commit_old[1], BuildMesh),
            "preparation rebuilt an active mesh or missed its hidden target");
        zox_remove(zox_tst_commit_prepared[0], BuildMesh);
        zox_remove(zox_tst_commit_prepared[1], BuildMesh);
        if (has_plans) {
            zox_tst_check(zox_get(zox_tst_commit_prepared[0], MeshBorderDepths)->value[direction_right] == 3,
                "the centre did not plan its neighbour's committed depth");
            zox_tst_check(zox_get(zox_tst_commit_prepared[1], MeshBorderDepths)->value[direction_left] == 4,
                "the neighbour did not plan the centre's committed depth");
            zox_tst_check(zox_get(zox_tst_commit_prepared[1], MeshBorderDepths)->value[direction_right] == 2 &&
                zox_getv(zox_tst_commit_outside_chunk, RenderDepth) == 4,
                "an outside chunk's pending target replaced its active depth in the plan");
        }
        entity collected[4], initiators[4];
        byte collected_depths[4], count = 0, initiator_count = 0;
        zox_tst_check(chunk_mesh_group_collect(world, zox_tst_commit_chunks[0], collected, collected_depths, &count,
            initiators, &initiator_count, 4), "could not collect the two-chunk transition group");
        zox_tst_check(count == 2 && initiator_count == 1, "a stable neighbour pulled an outside chunk into the group");
        zox_tst_check(count == 2 && collected_depths[0] == 4 && collected_depths[1] == 3 &&
            chunk_mesh_group_owner(world, initiators, initiator_count) == zox_tst_commit_chunks[0],
            "the collected group had wrong depths or commit owner");
        zox_tst_commit_show(world, 0);
        zox_tst_commit_stage = 3;
        return 0;
    }
    if (zox_tst_commit_stage == 3) {
        zox_tst_check(zox_tst_commit_shown(world, 0, zox_tst_commit_prepared[0]) &&
            zox_tst_commit_shown(world, 1, zox_tst_commit_old[1]) && zox_has(zox_tst_commit_prepared[1], Disabled),
            "the centre-only antithesis did not leave the neighbour's old mesh active");
        zox_tst_check(!chunk_mesh_plan_valid(world, zox_tst_commit_chunks[1], zox_tst_commit_prepared[1]),
            "the centre-only swap did not invalidate the neighbour's old plan");
        const byte depths[2] = { 4, 3 };
        zox_tst_check(!chunk_mesh_group_ready(world, zox_tst_commit_chunks, depths, 2),
            "a stale neighbour plan passed group readiness");
        zox_tst_check(chunk_mesh_plan(world, zox_tst_commit_chunks[1], zox_tst_commit_prepared[1], zox_tst_commit_chunks,
            depths, 2), "could not replan after the centre's draw revision changed");
        zox_tst_commit_stage = 4;
        return 0;
    }
    if (zox_tst_commit_stage == 4) {
        zox_tst_check(chunk_mesh_plan_valid(world, zox_tst_commit_chunks[1], zox_tst_commit_prepared[1]),
            "the neighbour's replanned revision was not current");
        const byte depths[2] = { 4, 3 };
        zox_tst_check(chunk_mesh_group_commit(world, zox_tst_commit_chunks, depths, 2),
            "the ready two-chunk group did not commit");
        zox_tst_commit_stage = 5;
        return 0;
    }
    if (zox_tst_commit_stage == 5) {
        for (byte i = 0; i < 2; i++) {
            zox_tst_check(!zox_has(zox_tst_commit_prepared[i], MeshBorderDepths) &&
                !zox_has(zox_tst_commit_prepared[i], MeshBorderRevisions),
                "committed mesh [%i] retained its preparation-only border plan", i);
            zox_tst_commit_revisions[i] = chunk_draw_revision(world, zox_tst_commit_chunks[i]);
            chunk_mesh_show(world, zox_tst_commit_materials[i], zox_tst_commit_prepared[i]);
        }
        const byte depths[2] = { 4, 3 };
        zox_tst_commit_reused = chunk_mesh_prepare(world, zox_tst_commit_chunks[1], zox_tst_commit_materials[1], 3,
            zox_tst_commit_chunks, depths, 2);
        zox_setv(zox_tst_commit_outside_chunk, ChunkDrawRevision, 7);
        chunk_meshes_rebuild(world, zox_tst_commit_chunks[1]);
        zox_tst_check(zox_has(zox_tst_commit_prepared[1], MeshBorderDepths) &&
            zox_has(zox_tst_commit_prepared[1], MeshBorderRevisions) &&
            zox_get(zox_tst_commit_prepared[1], MeshBorderDepths)->value[direction_right] == 2 &&
            zox_get(zox_tst_commit_prepared[1], MeshBorderRevisions)->value[direction_right] == 7,
            "an ordinary active rebuild did not refresh its neighbour depth and draw revision");
        zox_remove(zox_tst_commit_prepared[1], BuildMesh);
        zox_tst_commit_stage = 6;
    }
    return zox_tst_commit_stage == 6;
}

void zox_tst_mesh_commit_check(ecs* world) {
    zox_tst_check(zox_tst_commit_reused == zox_tst_commit_old[1] &&
        zox_get_link(world, zox_tst_commit_materials[1], PreparingMesh) == zox_tst_commit_old[1] &&
        zox_has(zox_tst_commit_old[1], BuildMesh) && !zox_has(zox_tst_commit_prepared[1], BuildMesh),
        "the next same-lod revision did not reuse its disabled old mesh without rebuilding the active one");
    for (byte i = 0; i < 2; i++) {
        zox_tst_check(zox_tst_commit_shown(world, i, zox_tst_commit_prepared[i]),
            "committed material [%i] did not show its prepared mesh", i);
        zox_tst_check(zox_has(zox_tst_commit_old[i], Disabled), "committed material [%i] left its old mesh enabled", i);
        const entity preparing = i == 1 ? zox_tst_commit_old[i] : 0;
        zox_tst_check(zox_get_link(world, zox_tst_commit_materials[i], PreparingMesh) == preparing,
            "committed material [%i] had the wrong next preparing link", i);
        zox_tst_check(chunk_draw_revision(world, zox_tst_commit_chunks[i]) == zox_tst_commit_revisions[i],
            "showing an unchanged active mesh churned chunk [%i]'s draw revision", i);
        zox_delete(zox_tst_commit_prepared[i]);
        zox_delete(zox_tst_commit_old[i]);
        zox_delete(zox_tst_commit_materials[i]);
        zox_delete(zox_tst_commit_chunks[i]);
    }
    zox_delete(zox_tst_commit_outside_mesh);
    zox_delete(zox_tst_commit_outside_material);
    zox_delete(zox_tst_commit_outside_chunk);
}

entity zox_tst_first_chunks[3], zox_tst_first_material, zox_tst_first_mesh;
byte zox_tst_first_stage = 0;

byte zox_tst_first_group_ready(ecs* world) {
    if (zox_tst_first_stage) {
        return 1;
    }
    zox_tst_first_stage = 1;
    for (byte i = 0; i < 3; i++) {
        const entity chunk = zox_tst_first_chunks[i] = zox_new();
        zox_add(chunk, Chunk3);
        zox_setv(chunk, NodeDepth, 4);
        zox_setv(chunk, RenderDepth, i == 2 ? 3 : 4);
        zox_set(chunk, ChunkNeighbors, { 0 });
        if (i < 2) {
            zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_toggle);
            zox_setv(chunk, GenerateChunk, 0);
        }
    }
    zox_get_mut(zox_tst_first_chunks[0], ChunkNeighbors)->value[direction_right] = zox_tst_first_chunks[1];
    zox_get_mut(zox_tst_first_chunks[1], ChunkNeighbors)->value[direction_left] = zox_tst_first_chunks[0];
    zox_get_mut(zox_tst_first_chunks[1], ChunkNeighbors)->value[direction_right] = zox_tst_first_chunks[2];
    zox_get_mut(zox_tst_first_chunks[2], ChunkNeighbors)->value[direction_left] = zox_tst_first_chunks[1];
    zox_tst_first_material = zox_new();
    zox_add(zox_tst_first_material, ChunkMaterial);
    zox_set_parent(world, zox_tst_first_material, zox_tst_first_chunks[2]);
    zox_tst_first_mesh = zox_new();
    zox_add(zox_tst_first_mesh, ChunkMesh);
    zox_setv(zox_tst_first_mesh, RenderDepth, 3);
    zox_set_parent(world, zox_tst_first_mesh, zox_tst_first_material);
    zox_link(world, zox_tst_first_material, ActiveMesh, zox_tst_first_mesh);
    return 0;
}

void zox_tst_first_group_check(ecs* world) {
    entity collected[4], initiators[4];
    byte depths[4], count = 0, initiator_count = 0;
    zox_tst_check(chunk_mesh_group_collect(world, zox_tst_first_chunks[0], collected, depths, &count, initiators,
        &initiator_count, 4) && count == 1 && chunk_mesh_group_owner(world, initiators, initiator_count) == zox_tst_first_chunks[0],
        "two first meshes formed a loading barrier instead of an independent first reveal");
    zox_tst_check(chunk_mesh_group_collect(world, zox_tst_first_chunks[1], collected, depths, &count, initiators,
        &initiator_count, 4) && count == 2 && initiator_count == 2 &&
        chunk_mesh_group_owner(world, initiators, initiator_count) == zox_tst_first_chunks[0],
        "a first reveal beside active terrain had wrong group or ownership");
    zox_tst_check(count == 2 && depths[0] == 4 && depths[1] == 3, "the first reveal pair had wrong planned depths");
    zox_delete(zox_tst_first_mesh);
    zox_delete(zox_tst_first_material);
    for (byte i = 0; i < 3; i++) {
        zox_delete(zox_tst_first_chunks[i]);
        zox_tst_first_chunks[i] = 0;
    }
}

entity zox_tst_invariant_chunk;

byte zox_tst_lod_invariant_ready(ecs* world) {
    if (zox_tst_invariant_chunk) {
        return 1;
    }
    zox_tst_invariant_chunk = zox_new();
    zox_setv(zox_tst_invariant_chunk, VoxelNodeLock, 0);
    VoxelNode voxels;
    create_VoxelNode(&voxels);
    voxels.value = 1;
    set_VoxelNode(&voxels, 3, (byte3) { 0, 0, 0 }, 0);
    optimize_reduce_VoxelNode(&voxels);
    zox_set_data(zox_tst_invariant_chunk, VoxelNode, voxels);
    return 0;
}

void zox_tst_lod_invariant_check(ecs* world) {
    const byte expected[6] = { 0, 1, 0, 1, 0, 1 };
    for (byte d = 0; d < 6; d++) {
        zox_tst_check(chunk_border_lod_invariant(world, zox_tst_invariant_chunk, d, 2, 3) == expected[d],
            "direction [%i] wrongly classified a changed fine border", d);
        zox_tst_check(chunk_border_lod_invariant(world, zox_tst_invariant_chunk, d, 2, 1),
            "direction [%i] did not preserve an identical coarse border", d);
    }
    zox_tst_check(chunk_border_lod_invariant(world, zox_tst_invariant_chunk, direction_left, 2, 2),
        "an unchanged LOD was not invariant");
    zox_tst_check(!chunk_border_lod_invariant(world, zox_tst_invariant_chunk, direction_right, chunk_side_open, 3),
        "a first reveal was incorrectly treated as an unchanged border");
    VoxelNode* voxels = zox_getm(zox_tst_invariant_chunk, VoxelNode);
    // The odd tangent coordinates are between the old coarsening samples on both X faces.
    set_VoxelNode(voxels, 3, (byte3) { 0, 3, 5 }, 0);
    set_VoxelNode(voxels, 3, (byte3) { 7, 3, 5 }, 0);
    optimize_reduce_VoxelNode(voxels);
    for (byte d = 0; d < 6; d++) {
        zox_tst_check(chunk_border_lod_invariant(world, zox_tst_invariant_chunk, d, 3, 1) == (d == direction_up || d == direction_front),
            "direction [%i] wrongly classified a two-level coarsening", d);
    }
    collapse_VoxelNode(voxels);
    zox_delete(zox_tst_invariant_chunk);
    zox_tst_invariant_chunk = 0;
}

entity zox_tst_queue_parent;
entity zox_tst_queue_chunks[3];
byte zox_tst_queue_stage = 0;

byte zox_tst_transition_queue_ready(ecs* world) {
    if (zox_tst_queue_stage) {
        return 1;
    }
    zox_tst_queue_stage = 1;
    zox_tst_queue_parent = zox_new();
    zox_setv(zox_tst_queue_parent, ChunkTransitionQueue, 0);
    const double now = zox_current_time;
    const byte distances[3] = { 9, 1, 9 };
    const double ages[3] = { 15, 10, 0 };
    for (byte i = 0; i < 3; i++) {
        const entity chunk = zox_tst_queue_chunks[i] = zox_new();
        zox_add(chunk, Chunk3);
        zox_setv(chunk, RenderDistance, distances[i]);
        zox_setv(chunk, RenderDepth, 0);
        zox_setv(chunk, ChunkNeighbors, { 0 });
        zox_setv(chunk, ChunkTransitionQueued, now - ages[i]);
        zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_toggle);
        zox_set_parent(world, chunk, zox_tst_queue_parent);
    }
    return 0;
}

void zox_tst_transition_queue_check(ecs* world) {
    chunk_mesh_queue_fill(world, zox_tst_queue_parent);
    const ChunkTransitionQueue* queue = zox_get(zox_tst_queue_parent, ChunkTransitionQueue);
    zox_tst_check(queue->length == 3, "transition queue contains [%i] roots, expected 3", queue->length);
    const byte expected[3] = { 1, 0, 2 };
    for (byte i = 0; i < 3 && i < queue->length; i++) {
        zox_tst_check(queue->value[i].chunk == zox_tst_queue_chunks[expected[i]],
            "transition queue position [%i] has wrong chunk or aging", i);
    }
    const entity first = zox_tst_queue_chunks[0], second = zox_tst_queue_chunks[1];
    zox_setv(first, ChunkPosition, ((int3) { 1, 0, 0 }));
    zox_setv(second, ChunkPosition, ((int3) { 0, 0, 0 }));
    ChunkNeighbors* first_neighbors = zox_getm(first, ChunkNeighbors);
    ChunkNeighbors* second_neighbors = zox_getm(second, ChunkNeighbors);
    first_neighbors->value[direction_right] = second;
    second_neighbors->value[direction_left] = first;
    zox_tst_check(!chunk_transition_owns(world, first), "a higher-priority neighbour did not take ownership");
    zox_tst_check(chunk_transition_owns(world, second), "the lower-priority chunk did not own its group");
    zox_setv(first, ChunkPosition, ((int3) { 0, 0, 0 }));
    zox_setv(second, ChunkPosition, ((int3) { 7, 0, 0 }));
    zox_tst_check(chunk_transition_owns(world, first) && !chunk_transition_owns(world, second),
        "equal-priority ownership did not use the lower entity id");
    first_neighbors->value[direction_right] = 0;
    second_neighbors->value[direction_left] = 0;
    for (byte i = 0; i < 3; i++) {
        zox_delete(zox_tst_queue_chunks[i]);
        zox_tst_queue_chunks[i] = 0;
    }
    zox_delete(zox_tst_queue_parent);
    zox_tst_queue_parent = 0;
}

void zox_tsts_chunks3_sides() {
    zox_tst_add("chunk_sides", zox_tst_chunk_sides_ready, zox_tst_chunk_sides_check, 30);
    zox_tst_add("chunk_lod_faces", zox_tst_chunk_lod_faces_ready, zox_tst_chunk_lod_faces_check, 30);
    zox_tst_add("chunk_lod_toggle_side", zox_tst_lod_toggle_side_ready, zox_tst_lod_toggle_side_check, 10);
    zox_tst_set_game("chunk_lod_toggle_side");
    zox_tst_add("chunk_lod_mesh_plan", zox_tst_lod_mesh_plan_ready, zox_tst_lod_mesh_plan_check, 10);
    zox_tst_add("chunk_lod_commit_oracle", zox_tst_lod_commit_oracle_ready, zox_tst_lod_commit_oracle_check, 10);
    zox_tst_add("chunk_mesh_commit", zox_tst_mesh_commit_ready, zox_tst_mesh_commit_check, 10);
    zox_tst_add("chunk_first_group", zox_tst_first_group_ready, zox_tst_first_group_check, 10);
    zox_tst_add("chunk_lod_invariant", zox_tst_lod_invariant_ready, zox_tst_lod_invariant_check, 10);
    zox_tst_add("chunk_transition_queue", zox_tst_transition_queue_ready, zox_tst_transition_queue_check, 10);
    zox_tst_add("chunk_neighbor_rebuild", zox_tst_neighbor_rebuild_ready, zox_tst_neighbor_rebuild_check, 10);
}
