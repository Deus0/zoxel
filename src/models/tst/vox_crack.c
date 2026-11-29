// tst: vox_crack, a vox's cracks (fun/crack.c), on arrays set by hand, no world
//  - a hit on its top grows: each frame cracks every voxel the one before did and more, none before its hit's frame
//  - its walks wrap round the edges: some crack on a side face, not just the top it hit
//  - a hit near a crack showing starts none; the same hit and seed crack the same voxels
//  - spread: more of it cracked each frame of damage, away from the hits too
//  - widened: its cracks spread a voxel a frame round their lines, more of it each frame, all of it on its last (black
//      as it breaks); past its last it pops: none left after zox_vox_crack_pop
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
    // spread: small cracks over it, more each frame
    byte* spread = malloc(voxels);
    memset(spread, 255, voxels);
    vox_crack_spread(spread, length, zox_tst_vc_frames, 91);
    int spread_grew = 0;
    for (int f = 2; f < zox_tst_vc_frames - 1; f++) {
        spread_grew += zox_tst_vc_cracked(spread, f) > zox_tst_vc_cracked(spread, f - 1);
    }
    zox_tst_check(!zox_tst_vc_cracked(spread, 0), "spread cracks open on its first frame (none till it's damaged)");
    zox_tst_check(spread_grew >= zox_tst_vc_frames - 4, "spread cracks grew on [%i] frames", spread_grew);
    zox_log("[tst] vox_crack: spread [%i] voxels by its second frame, [%i] by its second last", zox_tst_vc_cracked(spread, 1),
        zox_tst_vc_cracked(spread, zox_tst_vc_frames - 2));
    free(spread);
    // widened: more each frame, all of it on its last
    byte* widened = malloc(voxels);
    vox_crack_widen(cracks, widened, length, zox_tst_vc_frames);
    int covered_last = 0, wider = 0;
    for (int f = 3; f < zox_tst_vc_frames; f++) {
        wider += zox_tst_vc_cracked(widened, f) > zox_tst_vc_cracked(widened, f - 1);
    }
    covered_last = zox_tst_vc_cracked(widened, zox_tst_vc_frames - 1);
    zox_tst_check(zox_tst_vc_cracked(widened, 2) < voxels / 4, "[%i] voxels cracked on its hit's frame, more than its lines",
        zox_tst_vc_cracked(widened, 2));
    zox_tst_check(wider >= zox_tst_vc_frames - 5, "its cracks widened on [%i] frames", wider);
    zox_tst_check(covered_last == voxels, "[%i] of [%i] voxels cracked on its last frame (all black as it breaks)",
        covered_last, voxels);
    zox_log("[tst] vox_crack: widened [%i] voxels on its hit's frame, [%i] two later, [%i] on its last",
        zox_tst_vc_cracked(widened, 2), zox_tst_vc_cracked(widened, 4), covered_last);
    free(widened);
    color_rgb colors[3];
    const color_rgb source[2] = { { 200, 150, 100 }, { 90, 200, 60 } };
    vox_crack_colors(colors, source, 2);
    zox_tst_check(colors[0].r == source[0].r && colors[2].r == vox_crack_color.r, "its colours aren't its own, then the crack's");
    // a voxel at a frame: popping, crumbling
    int left = 0, crumbled = 0, kept = 0, widen_kept = 0;
    for (int i = 0; i < voxels; i++) {
        left += vox_crack_voxel(1, 255, 255, i, zox_tst_vc_frames + zox_vox_crack_pop - 1, zox_tst_vc_frames, 0, 3, 77) != 0;
        crumbled += vox_crack_voxel(1, 0, 0, i, 5, zox_tst_vc_frames, 255, 3, 77) == 0;
        kept += vox_crack_voxel(1, 0, 0, i, 5, zox_tst_vc_frames, 0, 3, 77) == 3;
        widen_kept += vox_crack_voxel(1, 255, 0, i, 5, zox_tst_vc_frames, 255, 3, 77) == 3;
    }
    zox_tst_check(!left, "[%i] voxels left once it popped", left);
    zox_tst_check(crumbled == voxels, "crumble 255 left [%i] cracked voxels", voxels - crumbled);
    zox_tst_check(kept == voxels, "crumble 0 took [%i] cracked voxels", voxels - kept);
    zox_tst_check(widen_kept == voxels, "crumble took [%i] widened voxels (only its lines crumble)", voxels - widen_kept);
    free(cracks);
    free(again);
}
