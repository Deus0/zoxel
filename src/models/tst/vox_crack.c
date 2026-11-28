// tst: vox_crack, a vox's cracks (fun/crack.c), on arrays set by hand, no world
//  - a hit on its top grows: each frame cracks every voxel the one before did and more, none before its hit's frame
//  - its walks wrap round the edges: some crack on a side face, not just the top it hit
//  - a hit near a crack starts none; the same hit and seed crack the same voxels
//  - its colours darken each frame, black on its last; past its last it pops: none of it left after zox_vox_crack_pop
//  - crumble: a cracked voxel gone (all of them at 255), none at 0
//  - run: bash bsh/tst.sh vox_crack
#define zox_tst_vc_length 16
#define zox_tst_vc_frames 10

static inline int zox_tst_vc_cracked(const byte* cracks, int frame) {
    int count = 0;
    for (int i = 0; i < zox_tst_vc_length * zox_tst_vc_length * zox_tst_vc_length; i++) {
        count += cracks[i] <= frame;
    }
    return count;
}

byte zox_tst_vox_crack_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_vox_crack_check(ecs* world) {
    (void) world;
    const int length = zox_tst_vc_length;
    const int voxels = length * length * length;
    byte* cracks = malloc(voxels);
    byte* again = malloc(voxels);
    memset(cracks, 255, voxels);
    memset(again, 255, voxels);
    const float3 top = { 0.4f, 1, 0.6f };
    const float3 up = { 0, 1, 0 };
    zox_tst_check(vox_crack_add(cracks, length, top, up, 2, zox_tst_vc_frames, 77), "the first hit made no crack");
    vox_crack_add(again, length, top, up, 2, zox_tst_vc_frames, 77);
    zox_tst_check(!memcmp(cracks, again, voxels), "the same hit and seed cracked differently");
    // grows, from its frame
    zox_tst_check(!zox_tst_vc_cracked(cracks, 1), "[%i] voxels cracked before the hit's frame", zox_tst_vc_cracked(cracks, 1));
    int grew = 0;
    for (int f = 3; f < zox_tst_vc_frames; f++) {
        grew += zox_tst_vc_cracked(cracks, f) > zox_tst_vc_cracked(cracks, f - 1);
    }
    zox_tst_check(grew >= 4, "the crack grew on [%i] frames", grew);
    zox_log("[tst] vox_crack: [%i] voxels cracked on its hit's frame, [%i] on the last", zox_tst_vc_cracked(cracks, 2),
        zox_tst_vc_cracked(cracks, zox_tst_vc_frames - 1));
    // round the edges: cracked voxels below the top layer, on the sides
    int sides = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length - 1; y++) for (int z = 0; z < length; z++) {
        const byte on_side = x == 0 || z == 0 || x == length - 1 || z == length - 1;
        sides += on_side && cracks[vox_crack_index(length, x, y, z)] != 255;
    }
    zox_tst_check(sides > 0, "no crack went over an edge onto a side");
    // a hit beside it starts none
    zox_tst_check(!vox_crack_add(cracks, length, (float3) { 0.42f, 1, 0.6f }, up, 4, zox_tst_vc_frames, 77),
        "a hit beside a crack made another");
    // its colours: darker each frame, black on its last
    const color_rgb source[2] = { { 200, 150, 100 }, { 90, 200, 60 } };
    color_rgb colors[3];
    int last_r = 256;
    for (int f = 0; f < zox_tst_vc_frames; f++) {
        vox_crack_colors(colors, source, 2, f, zox_tst_vc_frames);
        zox_tst_check(colors[0].r <= last_r, "frame [%i] lighter [%i] than the one before [%i]", f, colors[0].r, last_r);
        last_r = colors[0].r;
    }
    zox_tst_check(!colors[0].r && !colors[1].g, "its last frame isn't black [%i %i]", colors[0].r, colors[1].g);
    zox_tst_check(colors[2].r == vox_crack_color.r, "the crack colour isn't after its own");
    // a voxel at a frame: popping, crumbling
    int left = 0, crumbled = 0, kept = 0;
    for (int i = 0; i < voxels; i++) {
        left += vox_crack_voxel(1, 255, i, zox_tst_vc_frames + zox_vox_crack_pop - 1, zox_tst_vc_frames, 0, 3, 77) != 0;
        crumbled += vox_crack_voxel(1, 0, i, 5, zox_tst_vc_frames, 255, 3, 77) == 0;
        kept += vox_crack_voxel(1, 0, i, 5, zox_tst_vc_frames, 0, 3, 77) == 3;
    }
    zox_tst_check(!left, "[%i] voxels left once it popped", left);
    zox_tst_check(crumbled == voxels, "crumble 255 left [%i] cracked voxels", voxels - crumbled);
    zox_tst_check(kept == voxels, "crumble 0 took [%i] cracked voxels", voxels - kept);
    free(cracks);
    free(again);
}
