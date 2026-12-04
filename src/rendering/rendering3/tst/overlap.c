// Shared vox-instance overlap detection: world positions quantised to 1/64m, the same cell used by grass_overlap.
// vox_instance_overlap proves the helper here with hand-set positions, including deliberate copies (its antithesis),
// so the integration test doesn't need a random LOD overlap to exercise the detector.
typedef struct {
    int3 at;
    entity e;
} zox_tst_overlap_spot;

static int zox_tst_overlap_compare(const void* a, const void* b) {
    const zox_tst_overlap_spot* x = a;
    const zox_tst_overlap_spot* y = b;
    const int3 p = x->at, q = y->at;
    if (p.x != q.x) return p.x < q.x ? -1 : 1;
    if (p.y != q.y) return p.y < q.y ? -1 : 1;
    if (p.z != q.z) return p.z < q.z ? -1 : 1;
    return x->e < y->e ? -1 : x->e > y->e ? 1 : 0;
}

static inline int3 zox_tst_overlap_position(float3 p) {
    return (int3) { (int) floorf(p.x * 64), (int) floorf(p.y * 64), (int) floorf(p.z * 64) };
}

// sorts the spots, returns the copies past the first at each place, and records up to max adjacent pairs
static int zox_tst_overlap_pairs(zox_tst_overlap_spot* spots, int count, int2* pairs, int max) {
    if (count < 2) {
        return 0;
    }
    qsort(spots, count, sizeof(zox_tst_overlap_spot), zox_tst_overlap_compare);
    int copies = 0;
    for (int i = 1; i < count; i++) {
        if (!int3_equals(spots[i - 1].at, spots[i].at)) {
            continue;
        }
        if (copies < max) {
            pairs[copies] = (int2) { i - 1, i };
        }
        copies++;
    }
    return copies;
}

byte zox_tst_vox_instance_overlap_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_vox_instance_overlap_check(ecs* world) {
    (void) world;
    int2 pairs[4];
    zox_tst_check(0 == zox_tst_overlap_pairs(NULL, 0, NULL, 0), "empty input has copies");

    zox_tst_overlap_spot unique[3] = {
        { .at = { 1, 2, 3 }, .e = 1 },
        { .at = { -1, 2, 3 }, .e = 2 },
        { .at = { 1, 2, 4 }, .e = 3 },
    };
    zox_tst_check(zox_tst_overlap_pairs(unique, 3, pairs, 4) == 0, "distinct positions overlap");

    zox_tst_overlap_spot copy[2] = {
        { .at = zox_tst_overlap_position((float3) { 1, 2, 3 }), .e = 12 },
        { .at = zox_tst_overlap_position((float3) { 1.001f, 2.001f, 3.001f }), .e = 11 },
    };
    const int copies = zox_tst_overlap_pairs(copy, 2, pairs, 4);
    zox_tst_check(copies == 1, "a deliberate copy wasn't found");
    if (copies == 1) {
        zox_tst_check(copy[pairs[0].x].e == 11 && copy[pairs[0].y].e == 12, "the copy's pair wasn't returned");
    }

    zox_tst_overlap_spot triple[3] = {
        { .at = { 4, 5, 6 }, .e = 21 },
        { .at = { 4, 5, 6 }, .e = 22 },
        { .at = { 4, 5, 6 }, .e = 23 },
    };
    zox_tst_check(zox_tst_overlap_pairs(triple, 3, pairs, 4) == 2, "three instances at one place aren't two copies");

    zox_tst_overlap_spot mixed[5] = {
        { .at = { 8, 0, 0 }, .e = 31 },
        { .at = { -2, 0, 0 }, .e = 32 },
        { .at = { 8, 0, 0 }, .e = 33 },
        { .at = { -2, 0, 0 }, .e = 34 },
        { .at = { 9, 0, 0 }, .e = 35 },
    };
    zox_tst_check(zox_tst_overlap_pairs(mixed, 5, pairs, 2) == 2, "unsorted separate copies weren't both counted");
}

void zox_tsts_vox_instance_overlap(ecs* world) {
    zox_tst_add("vox_instance_overlap", zox_tst_vox_instance_overlap_ready, zox_tst_vox_instance_overlap_check, 20);
}
