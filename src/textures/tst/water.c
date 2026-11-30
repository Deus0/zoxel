// tst: texture_water, the animated water's frames, ripples over its fill (gen/water.c): quantized, animated, tiling
//  - every pixel within fill -22 to fill +40, one of its 4 shades, its alpha kept
//  - every frame changes from the one before, it animates
//  - whole wave numbers: its ripple continues across its seam, and its loop leads back into the first frame
//  - extreme fills clamp without wrapping, custom alpha is kept, and one seed reproduces its frames
//  - a non-square texture tiles across both axes and loops on every pixel
//  - run: bash bsh/tst.sh texture_water
static int zox_tst_water_off_shades(const color* data, int2 size, byte frames, color fill) {
    const int shades[4] = { -22, -8, 8, 40 };
    int off = 0;
    for (int i = 0; i < frames * size.x * size.y; i++) {
        const byte channels[3] = { data[i].r, data[i].g, data[i].b };
        const byte fills[3] = { fill.r, fill.g, fill.b };
        for (int c = 0; c < 3; c++) {
            int matches = 0;
            for (int s = 0; s < 4; s++) {
                matches += channels[c] == int_min(int_max(fills[c] + shades[s], 0), 255);
            }
            off += !matches;
        }
        off += data[i].a != fill.a;
    }
    return off;
}

void zox_tst_texture_water_check(ecs* world) {
    (void) world;
    const int2 size = int2_single(16);
    const byte frames = zox_water_frames;
    const int seed = 7;
    const color fill = { 40, 90, 160, zox_water_alpha };
    color* data = malloc(frames * size.x * size.y * sizeof(color));
    generate_texture_water(data, size, frames, fill, seed);
    // one of its 4 shades about its fill, its alpha kept
    const int off = zox_tst_water_off_shades(data, size, frames, fill);
    zox_tst_check(!off, "[%i] channels off its quantized shades", off);
    // it animates: every frame differs from the one before
    int still = 0;
    for (int f = 0; f < frames - 1; f++) {
        int same = 1;
        for (int i = 0; i < size.x * size.y; i++) {
            same &= color_equal(data[(f + 1) * size.x * size.y + i], data[f * size.x * size.y + i]);
        }
        still += same;
    }
    zox_tst_check(!still, "[%i] frames as still as the frame before", still);
    // whole wave numbers: the ripple continues one step past its edges, and its frames loop back to the first
    int seam = 0;
    for (int y = 0; y < size.y; y++) {
        seam += fabsf(water_ripple(0, y, 3, size, frames, seed) - water_ripple(size.x, y, 3, size, frames, seed)) > 1e-3f;
        seam += fabsf(water_ripple(size.x - 1, y, 3, size, frames, seed) - water_ripple(-1, y, 3, size, frames, seed)) > 1e-3f;
    }
    zox_tst_check(!seam, "[%i] seam pixels don't continue the ripple", seam);
    int loop = 0;
    for (int x = 0; x < size.x; x++) {
        loop += fabsf(water_ripple(x, 0, frames, size, frames, seed) - water_ripple(x, 0, 0, size, frames, seed)) > 1e-3f;
    }
    zox_tst_check(!loop, "[%i] pixels don't loop back into the first frame", loop);
    const int count = frames * size.x * size.y;
    color* again = malloc(count * sizeof(color));
    generate_texture_water(again, size, frames, fill, seed);
    zox_tst_check(memcmp(data, again, count * sizeof(color)) == 0, "one seed made different water frames");
    generate_texture_water(again, size, frames, fill, seed + 1);
    zox_tst_check(memcmp(data, again, count * sizeof(color)) != 0, "different seeds made the same water frames");
    const color extreme = { 5, 250, 128, 77 };
    generate_texture_water(again, size, frames, extreme, seed);
    const int extreme_off = zox_tst_water_off_shades(again, size, frames, extreme);
    zox_tst_check(!extreme_off, "[%i] extreme fill channels wrapped or changed alpha", extreme_off);
    free(again);
    const int2 rectangular = { 8, 4 };
    int rectangular_seam = 0;
    for (int y = 0; y < rectangular.y; y++) {
        rectangular_seam += fabsf(water_ripple(0, y, 3, rectangular, frames, seed) -
            water_ripple(rectangular.x, y, 3, rectangular, frames, seed)) > 1e-3f;
    }
    for (int x = 0; x < rectangular.x; x++) {
        rectangular_seam += fabsf(water_ripple(x, 0, 3, rectangular, frames, seed) -
            water_ripple(x, rectangular.y, 3, rectangular, frames, seed)) > 1e-3f;
    }
    for (int y = 0; y < rectangular.y; y++) {
        for (int x = 0; x < rectangular.x; x++) {
            rectangular_seam += fabsf(water_ripple(x, y, frames, rectangular, frames, seed) -
                water_ripple(x, y, 0, rectangular, frames, seed)) > 1e-3f;
        }
    }
    zox_tst_check(!rectangular_seam, "[%i] non-square water seam or loop samples differ", rectangular_seam);
    free(data);
}
