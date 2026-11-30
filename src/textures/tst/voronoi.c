// tst: texture_voronoi, the closest voronoi point of a pixel (gen/voronoi2D.c), wrapped round the texture's edges
//  - a pixel near one edge finds the point past the opposite edge's, closer than the point inside
//  - the point inside the texture still wins where it's closest
//  - all four diagonal wrapped copies can win at the corners
//  - region colour variance is independent per channel, and one seed reproduces the same texture
//  - run: bash bsh/tst.sh texture_voronoi
void zox_tst_texture_voronoi_check(ecs* world) {
    (void) world;
    const int2 size = int2_single(16);
    const int2 points[2] = { { 2, 2 }, { 13, 14 } };
    // the corner pixels: the far point wrapped round both edges is the closest
    zox_tst_check(get_closest_index((int2) { 15, 0 }, points, 2, size) == 1,
        "a top right pixel isn't closest to the bottom right point wrapped round");
    zox_tst_check(get_closest_index((int2) { 0, 15 }, points, 2, size) == 1,
        "a bottom left pixel isn't closest to the bottom right point wrapped round");
    // inside the texture, the inside point wins
    zox_tst_check(get_closest_index((int2) { 3, 3 }, points, 2, size) == 0,
        "a pixel near the top left point isn't closest to it");
    zox_tst_check(get_closest_index((int2) { 14, 13 }, points, 2, size) == 1,
        "a pixel near the bottom right point isn't closest to it");
    // a wrapped copy closer than a point inside: without the wrap, the inside point would win
    const int2 pair[2] = { { 5, 5 }, { 8, 8 } };
    zox_tst_check(get_closest_index((int2) { 15, 5 }, pair, 2, size) == 0,
        "a point's copy past the right edge isn't closest to its own pixel");
    const int2 pair2[2] = { { 14, 5 }, { 8, 5 } };
    zox_tst_check(get_closest_index((int2) { 1, 5 }, pair2, 2, size) == 0,
        "a point's copy past the left edge isn't closest to its own pixel");
    const int2 corners[4] = { { 0, 0 }, { 15, 0 }, { 0, 15 }, { 15, 15 } };
    const int2 corner_points[4] = { { 14, 14 }, { 1, 14 }, { 14, 1 }, { 1, 1 } };
    int diagonal_wrong = 0;
    for (int i = 0; i < 4; i++) {
        const int2 diagonal[2] = { corner_points[i], { 7, 7 } };
        diagonal_wrong |= get_closest_index(corners[i], diagonal, 2, size) != 0;
    }
    zox_tst_check(!diagonal_wrong, "a diagonal wrapped point wasn't closest at a texture corner");
    const color base = { 20, 40, 80, 255 }, variance = { 0, 16, 16, 0 };
    color first[16 * 16], second[16 * 16];
    zox_srand(123);
    voronoi2D(first, size, base, variance, 1);
    zox_srand(123);
    voronoi2D(second, size, base, variance, 1);
    zox_tst_check(memcmp(first, second, sizeof(first)) == 0, "one seed made different voronoi textures");
    byte greens[256] = { 0 }, blues[256] = { 0 };
    int wrong_base = 0, green_count = 0, blue_count = 0;
    for (int i = 0; i < 16 * 16; i++) {
        wrong_base += first[i].r != base.r || first[i].a != 255;
        greens[first[i].g] = 1;
        blues[first[i].b] = 1;
    }
    for (int i = 0; i < 256; i++) {
        green_count += greens[i];
        blue_count += blues[i];
    }
    zox_tst_check(!wrong_base, "[%i] pixels changed the unvaried red or alpha channel", wrong_base);
    zox_tst_check(green_count > 1 && blue_count > 1,
        "green and blue didn't vary independently of zero red variance [%i %i]", green_count, blue_count);
}
