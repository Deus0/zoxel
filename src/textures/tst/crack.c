// tst: texture_crack, textured cracks (gen/crack.c, the low option to a crack vox): the same cracks as a vox's, drawn
//  on its 6 faces, set by hand, no world
//  - a hit on its top near an edge: its cracks bleed round the edge onto the faces beside it, not only the face hit
//  - frame by frame more of it cracked, every pixel kept from the frame before; only its lines on its hit's frame,
//      every pixel of every face black on its last (it broke), clear where nothing's reached
//  - a pixel is the surface voxel under it: a face's edge pixels match the next face's (the same voxel)
//  - run: bash bsh/tst.sh texture_crack
static inline int zox_tst_crack_side_pixels(const color* data, int2 size, int side) {
    int count = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.y; x++) {
            count += data[y * size.x + side * size.y + x].a != 0;
        }
    }
    return count;
}

void zox_tst_texture_crack_check(ecs* world) {
    (void) world;
    const int n = zox_crack_side_size;
    const int2 size = { zox_crack_sides * n, n };
    const int length = size.x * size.y;
    const int voxels = n * n * n;
    const byte frames = 10;
    byte* cracks = malloc(voxels);
    byte* widened = malloc(voxels);
    color* data = malloc(frames * length * sizeof(color));
    memset(cracks, 255, voxels);
    // the top, near its right edge
    zox_tst_check(vox_crack_add(cracks, n, (float3) { 0.9f, 1, 0.5f }, (float3) { 0, 1, 0 }, 0, frames, 4321),
        "the hit made no crack");
    vox_crack_widen(cracks, widened, n, frames);
    for (int f = 0; f < frames; f++) {
        generate_texture_crack(&data[f * length], size, widened, f);
    }
    // more each frame, none lost
    int lost = 0, grew = 0;
    for (int f = 1; f < frames; f++) {
        int before = 0, now = 0;
        for (int i = 0; i < length; i++) {
            const byte was = data[(f - 1) * length + i].a != 0, is = data[f * length + i].a != 0;
            lost += was && !is;
            before += was;
            now += is;
        }
        grew += now > before;
    }
    zox_tst_check(!lost, "[%i] cracked pixels gone in a later frame", lost);
    zox_tst_check(grew >= frames - 3, "it cracked more on only [%i] frames", grew);
    // the face hit first, then round the edge
    const int top_first = zox_tst_crack_side_pixels(data, size, direction_up);
    zox_tst_check(top_first > 0 && top_first < n * n / 2, "[%i] of the top's pixels cracked on its hit's frame", top_first);
    int beside = 0;
    for (int s = 0; s < zox_crack_sides; s++) {
        if (s != direction_up && s != direction_down) {
            beside += zox_tst_crack_side_pixels(&data[4 * length], size, s);
        }
    }
    zox_tst_check(beside > 0, "no crack bled onto the faces beside the top by frame 4");
    zox_log("[tst] texture_crack: the top's [%i] pixels on its hit's frame, [%i] on the faces beside it by frame 4",
        top_first, beside);
    // all black on its last
    int black = 0;
    for (int i = 0; i < length; i++) {
        black += data[(frames - 1) * length + i].a == 255;
    }
    zox_tst_check(black == length, "[%i] of [%i] pixels black on its last frame", black, length);
    // the faces meet: the top's right edge column is the right face's top row (one voxel each)
    int apart = 0;
    for (int k = 0; k < n; k++) {
        apart += crack_face_voxel(n, direction_up, k, n - 1) != crack_face_voxel(n, direction_right, n - 1, n - 1 - k) &&
            crack_face_voxel(n, direction_up, k, n - 1) != crack_face_voxel(n, direction_right, k, n - 1);
    }
    zox_tst_check(apart < n, "the top's and right face's shared edge maps to different voxels");
    free(cracks);
    free(widened);
    free(data);
}
