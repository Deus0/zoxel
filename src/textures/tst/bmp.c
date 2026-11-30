// tst: texture_bmp, loading a bmp (io/fun/bmp.c): its pixels and size as written, bottom up, its row padding read
//  - a 24 bit bmp: its colours, its black pixels transparent, its size
//  - an odd width 24 bit bmp: its rows padded to 4 bytes read as if unpadded
//  - a 32 bit bmp: its alpha kept, its black pixels not transparent
//  - a top-down bmp (negative height) loads to the same bottom-first texture layout
//  - 24 bit black is transparent and cyan becomes opaque black with the colour key; disabling it keeps both colours
//  - a file that isn't a bmp: a clean fail
//  - run: bash bsh/tst.sh texture_bmp
static void zox_tst_write_bmp_ex(const char* path, int w, int h, int bits, const byte* pixels, byte top_down) {
    // pixels: h rows, top first, each w * bits/8 bytes; the file stores them bottom up, rows padded to 4
    const int bpp = bits / 8;
    const int row = ((w * bpp + 3) / 4) * 4;
    FILE* f = fopen(path, "wb");
    if (!f) {
        zox_loge("[tst] texture_bmp: can't write [%s]", path);
        return;
    }
    byte header[54];
    memset(header, 0, sizeof(header));
    header[0] = 'B';
    header[1] = 'M';
    const uint32_t sizes[3] = { (uint32_t) (54 + row * h), 54, 40 };
    memcpy(header + 2, &sizes[0], 4);
    memcpy(header + 10, &sizes[1], 4);
    memcpy(header + 14, &sizes[2], 4);
    const int32_t dims[2] = { w, top_down ? -h : h };
    memcpy(header + 18, &dims[0], 4);
    memcpy(header + 22, &dims[1], 4);
    const uint16_t info[2] = { 1, (uint16_t) bits };
    memcpy(header + 26, &info[0], 2);
    memcpy(header + 28, &info[1], 2);
    fwrite(header, 1, 54, f);
    byte line[512];
    for (int row_index = 0; row_index < h; row_index++) {
        const int y = top_down ? row_index : h - 1 - row_index;
        // bmp's rows are bgr, bottom up unless its height is negative
        memset(line, 0, sizeof(line));
        for (int x = 0; x < w; x++) {
            const byte* p = pixels + ((size_t) y * w + x) * bpp;
            line[x * bpp + 0] = p[2];
            line[x * bpp + 1] = p[1];
            line[x * bpp + 2] = p[0];
            if (bpp == 4) {
                line[x * bpp + 3] = p[3];
            }
        }
        fwrite(line, 1, row, f);
    }
    fclose(f);
}

static void zox_tst_write_bmp(const char* path, int w, int h, int bits, const byte* pixels) {
    zox_tst_write_bmp_ex(path, w, h, bits, pixels, 0);
}

void zox_tst_texture_bmp_check(ecs* world) {
    (void) world;
    // a 4x2, 24 bit: its colours back, its black pixel transparent, the rest opaque
    byte pixels24[4 * 2 * 3];
    const byte top[12] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0 };
    const byte bottom[12] = { 10, 20, 30, 40, 50, 60, 70, 80, 90, 127, 128, 129 };
    memcpy(pixels24, top, 12);
    memcpy(pixels24 + 12, bottom, 12);
    zox_tst_write_bmp(zox_tst_path("test24.bmp"), 4, 2, 24, pixels24);
    TextureData data = { 0 };
    int2 size = int2_zero;
    zox_tst_check(load_texture_from_bmp(zox_tst_path("test24.bmp"), &data, &size), "a 24 bit bmp didn't load");
    if (!data.value) {
        return;
    }
    zox_tst_check(size.x == 4 && size.y == 2, "a 24 bit bmp's size [%ix%i]", size.x, size.y);
    int wrong = 0;
    for (int y = 0; y < 2; y++) {
        for (int x = 0; x < 4; x++) {
            const byte* src = (y == 0 ? bottom : top) + x * 3;
            const color c = data.value[y * 4 + x];
            wrong += c.r != src[0] || c.g != src[1] || c.b != src[2];
        }
    }
    wrong += data.value[7].a != 0;
    wrong += data.value[0].a != 255;
    zox_tst_check(!wrong, "[%i] pixels wrong from a 24 bit bmp", wrong);
    zox_tst_write_bmp_ex(zox_tst_path("test24top.bmp"), 4, 2, 24, pixels24, 1);
    TextureData top_down = { 0 };
    int2 top_down_size = int2_zero;
    zox_tst_check(load_texture_from_bmp(zox_tst_path("test24top.bmp"), &top_down, &top_down_size),
        "a top-down bmp didn't load");
    if (top_down.value) {
        zox_tst_check(top_down_size.x == size.x && top_down_size.y == size.y &&
            memcmp(top_down.value, data.value, 4 * 2 * sizeof(color)) == 0,
            "top-down and bottom-up files loaded to different pixels");
        dispose_TextureData(&top_down);
    }
    dispose_TextureData(&data);
    // an odd width 24 bit bmp: its rows are padded to 4 bytes in the file
    byte pixels24w[3 * 3];
    const byte row24w[9] = { 1, 2, 3, 4, 5, 6, 250, 251, 252 };
    memcpy(pixels24w, row24w, 9);
    zox_tst_write_bmp(zox_tst_path("test24w.bmp"), 3, 1, 24, pixels24w);
    TextureData data2 = { 0 };
    int2 size2 = int2_zero;
    zox_tst_check(load_texture_from_bmp(zox_tst_path("test24w.bmp"), &data2, &size2), "an odd width bmp didn't load");
    if (data2.value) {
        int wrong2 = size2.x != 3 || size2.y != 1;
        for (int x = 0; x < 3 && data2.value; x++) {
            wrong2 += data2.value[x].r != row24w[x * 3] || data2.value[x].g != row24w[x * 3 + 1] ||
                data2.value[x].b != row24w[x * 3 + 2];
        }
        zox_tst_check(!wrong2, "[%i] pixels wrong from the padded bmp", wrong2);
        dispose_TextureData(&data2);
    }
    // 24 bit colour key: cyan becomes opaque black, black transparent; disabled both keep their colours
    const byte keyed_pixels[6] = { 0, 255, 255, 0, 0, 0 };
    zox_tst_write_bmp(zox_tst_path("test24key.bmp"), 2, 1, 24, keyed_pixels);
    const byte transparency = bmp_transparency_hack;
    bmp_transparency_hack = 1;
    TextureData keyed = { 0 };
    int2 keyed_size = int2_zero;
    zox_tst_check(load_texture_from_bmp(zox_tst_path("test24key.bmp"), &keyed, &keyed_size),
        "a colour-keyed bmp didn't load");
    if (keyed.value) {
        zox_tst_check(keyed.value[0].r == 0 && keyed.value[0].g == 0 && keyed.value[0].b == 0 &&
            keyed.value[0].a == 255 && keyed.value[1].a == 0, "the 24 bit colour key wasn't applied");
        dispose_TextureData(&keyed);
    }
    bmp_transparency_hack = 0;
    TextureData unkeyed = { 0 };
    zox_tst_check(load_texture_from_bmp(zox_tst_path("test24key.bmp"), &unkeyed, &keyed_size),
        "an unkeyed bmp didn't load");
    if (unkeyed.value) {
        zox_tst_check(unkeyed.value[0].r == 0 && unkeyed.value[0].g == 255 && unkeyed.value[0].b == 255 &&
            unkeyed.value[0].a == 255 && unkeyed.value[1].a == 255, "disabled colour key changed the pixels");
        dispose_TextureData(&unkeyed);
    }
    bmp_transparency_hack = transparency;
    // a 32 bit bmp: its alpha kept, its black pixels not transparent
    byte pixels32[2 * 4];
    const byte row32[8] = { 255, 0, 0, 128, 0, 0, 0, 200 };
    memcpy(pixels32, row32, 8);
    zox_tst_write_bmp(zox_tst_path("test32.bmp"), 2, 1, 32, pixels32);
    TextureData data3 = { 0 };
    int2 size3 = int2_zero;
    zox_tst_check(load_texture_from_bmp(zox_tst_path("test32.bmp"), &data3, &size3), "a 32 bit bmp didn't load");
    if (data3.value) {
        int wrong3 = size3.x != 2 || size3.y != 1;
        wrong3 += data3.value[0].r != 255 || data3.value[0].a != 128;
        wrong3 += data3.value[1].r || data3.value[1].g || data3.value[1].b || data3.value[1].a != 200;
        zox_tst_check(!wrong3, "[%i] pixels wrong from a 32 bit bmp", wrong3);
        dispose_TextureData(&data3);
    }
    // a file that isn't a bmp: a clean fail
    zox_tst_write_bmp(zox_tst_path("not_bmp.bmp"), 2, 1, 24, pixels32);
    FILE* f = fopen(zox_tst_path("not_bmp.bmp"), "r+b");
    if (f) {
        fputc('x', f);
        fputc('y', f);
        fclose(f);
    }
    TextureData data4 = { 0 };
    int2 size4 = int2_zero;
    zox_tst_check(!load_texture_from_bmp(zox_tst_path("not_bmp.bmp"), &data4, &size4), "a not bmp file loaded");
    dispose_TextureData(&data4);
}
