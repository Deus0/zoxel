// tst: octree_components, an octree as a flecs component (zoxc_octree_linked, com/octree.c): its hooks keep the
// tree whole through an entity's life, and free it after
//  - ctor: a new component is a closed tree with the type's default value
//  - copy: zox_set_ptr copies a tree in (the caller keeps and frees its own), setting it again frees the old one,
//      a clone gets a deep copy (changing it leaves the original alone)
//  - move: tags added and removed move the entity between tables, its tree goes with it
//  - dtor: deleted entities free their trees; the heap is checked over rounds (glibc, no AddressSanitizer)
//  - the pure tests in _.c cover the tree functions; this one is the flecs side every voxel component relies on
//  - run: bash bsh/tst.sh octree_components
typedef struct {
    void* ptr;
    byte value;
    byte type;
} TstOctree;

#define zox_tst_octree_component_default 7

zoxc_octree_linked(TstOctree, byte, zox_tst_octree_component_default);
create_octree_setters(TstOctree);
create_octree_accessors(TstOctree);
zox_tag(TstOctreeA);
zox_tag(TstOctreeB);

#define zox_tst_octree_component_voxels 3000
#define zox_tst_octree_component_steps 8
#define zox_tst_octree_component_warmups 2
#define zox_tst_octree_component_rounds 8
#define zox_tst_octree_component_slack (64 * 1024)

void zox_components_tst_octrees(ecs* world) {
    zoxd_octree(TstOctree);
    zoxd_tag(TstOctreeA);
    zoxd_tag(TstOctreeB);
}

// a random tree and its dense reference, values in [1, 4) so every set voxel differs from the default
static inline void zox_tst_octree_component_build(TstOctree* tree, byte* reference) {
    octree_create(tree, sizeof(TstOctree), zox_tst_octree_component_default);
    memset(reference, zox_tst_octree_component_default, zox_tst_octree_volume);
    for (int i = 0; i < zox_tst_octree_component_voxels; i++) {
        const byte3 p = zox_tst_octree_random_position();
        const byte value = 1 + zox_tst_octree_rand() % 3;
        set_TstOctree(tree, zox_tst_octree_depth, p, value);
        reference[zox_tst_octree_index(p)] = value;
    }
}

static inline int zox_tst_octree_component_mismatches(const TstOctree* tree, const byte* reference) {
    if (!tree) {
        return zox_tst_octree_volume;
    }
    int mismatches = 0;
    for (int i = 0; i < zox_tst_octree_volume; i++) {
        if (getv_TstOctree(tree, zox_tst_octree_depth, zox_tst_octree_position(i)) != reference[i]) {
            mismatches++;
        }
    }
    return mismatches;
}

static inline void zox_tst_octree_component_round(ecs* world) {
    static byte reference[zox_tst_octree_volume];
    // ctor
    const entity e = zox_new();
    zox_add(e, TstOctree);
    const TstOctree* fresh = zox_get(e, TstOctree);
    zox_tst_check(fresh && !fresh->ptr && fresh->value == zox_tst_octree_component_default,
        "a new octree component isn't a closed tree of the default [%i]", fresh ? fresh->value : -1);
    // copy in, then free the caller's tree: the entity's must be its own
    TstOctree tree;
    zox_tst_octree_component_build(&tree, reference);
    zox_set_ptr(e, TstOctree, tree);
    collapse_TstOctree(&tree);
    int wrong = zox_tst_octree_component_mismatches(zox_get(e, TstOctree), reference);
    zox_tst_check(!wrong, "[%i] voxels differ after copying a tree in", wrong);
    // moves between tables
    wrong = 0;
    for (int step = 0; step < zox_tst_octree_component_steps; step++) {
        if (step & 1) {
            zox_remove(e, TstOctreeA);
            zox_add(e, TstOctreeB);
        } else {
            zox_remove(e, TstOctreeB);
            zox_add(e, TstOctreeA);
        }
        wrong += zox_tst_octree_component_mismatches(zox_get(e, TstOctree), reference);
    }
    zox_tst_check(!wrong, "[%i] voxels lost or changed by table moves", wrong);
    // a clone is a deep copy: a voxel changed in it stays the original's value in the original
    // zox_clone declares its own e, so the source goes by another name
    entity clone;
    {
        const entity source = e;
        zox_clone(source);
        clone = e;
    }
    const byte3 p = (byte3) { 3, 4, 5 };
    const byte before = reference[zox_tst_octree_index(p)];
    const byte changed = before == 9 ? 10 : 9;
    TstOctree* cloned = zox_getm(clone, TstOctree);
    set_TstOctree(cloned, zox_tst_octree_depth, p, changed);
    wrong = zox_tst_octree_component_mismatches(zox_get(e, TstOctree), reference);
    zox_tst_check(!wrong, "changing a clone changed [%i] voxels of its original", wrong);
    const byte clone_value = getv_TstOctree(zox_get(clone, TstOctree), zox_tst_octree_depth, p);
    zox_tst_check(clone_value == changed, "the clone's voxel is [%i], set to [%i]", clone_value, changed);
    // set again over a tree it holds: the old one is freed (the heap check sees it if not)
    zox_tst_octree_component_build(&tree, reference);
    zox_set_ptr(e, TstOctree, tree);
    collapse_TstOctree(&tree);
    wrong = zox_tst_octree_component_mismatches(zox_get(e, TstOctree), reference);
    zox_tst_check(!wrong, "[%i] voxels differ after setting a second tree", wrong);
    // dtor
    zox_delete(clone);
    zox_delete(e);
}

void zox_tst_octree_components_check(ecs* world) {
    zox_tst_octree_seed = 777;
    for (int i = 0; i < zox_tst_octree_component_warmups; i++) {
        zox_tst_octree_component_round(world);
    }
#if defined(__GLIBC__) && !defined(__SANITIZE_ADDRESS__)
    const long before = zox_tst_octree_heap();
    for (int i = 0; i < zox_tst_octree_component_rounds; i++) {
        zox_tst_octree_component_round(world);
    }
    const long grew = zox_tst_octree_heap() - before;
    zox_log("[tst] [metric] octree_components heap grew [%li] over [%i] rounds", grew,
        zox_tst_octree_component_rounds);
    zox_tst_check(grew < zox_tst_octree_component_slack, "octree components leaked [%li] bytes over [%i] rounds",
        grew, zox_tst_octree_component_rounds);
#else
    for (int i = 0; i < zox_tst_octree_component_rounds; i++) {
        zox_tst_octree_component_round(world);
    }
#endif
}
