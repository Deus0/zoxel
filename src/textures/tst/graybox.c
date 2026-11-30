// tst: texture_graybox, a graybox box in a texture (gen/graybox.c): its ring black, its inside gray, the rest kept
//  - a box not at the canvas's edge: only its pixels changed, its corners' ring black, its inside 125 gray
//  - run: bash bsh/tst.sh texture_graybox
void zox_tst_texture_graybox_check(ecs* world) {
    (void) world;
    const int2 size = int2_single(16);
    const int2 position = { 4, 5 }, box = { 6, 4 };
    const color kept = { 200, 30, 30, 255 };
    color data[16 * 16];
    generate_texture_fill(data, size, kept);
    generate_texture_graybox(data, size, position, box);
    int wrong = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const byte in_box = x >= position.x && x < position.x + box.x && y >= position.y && y < position.y + box.y;
            const byte on_ring = in_box && (x == position.x || y == position.y ||
                x == position.x + box.x - 1 || y == position.y + box.y - 1);
            const color expect = on_ring ? (color) { 0, 0, 0, 255 } : (in_box ? (color) { 125, 125, 125, 255 } : kept);
            wrong += !color_equal(data[y * size.x + x], expect);
        }
    }
    zox_tst_check(!wrong, "[%i] pixels wrong around the graybox", wrong);
    // a box at the canvas's edge: its ring on the canvas's border, no pixel past the box
    memset(data, 0, sizeof(data));
    generate_texture_graybox(data, size, int2_zero, size);
    int edge = 0;
    for (int i = 0; i < size.x; i++) {
        const int sides[4] = { i, (size.y - 1) * size.x + i, i * size.x, i * size.x + size.x - 1 };
        for (int s = 0; s < 4; s++) {
            edge += data[sides[s]].r || data[sides[s]].g || data[sides[s]].b;
        }
    }
    zox_tst_check(!edge, "[%i] border pixels not black with a full canvas box", edge);
}
