// tst: arrayd, a dynamic array component (zoxc_arrayd, flecs/comm/arrayd.c)
//  - an entity's copy: set with zox_set_ptr (copied in), re-set frees the old copy, deleted with the entity (its
//      dtor frees the array)
//  - 1000 entities with 50-long arrays, created and deleted: their arrays freed with them (leak-checked in a
//      memory build, bsh/build.sh --memory)
//  - run: bash bsh/tst.sh arrayd
zoxc_arrayd(array_d_test, byte4)

void zox_components_tst_arrayd(ecs* world) {
    zoxd_arrayd(array_d_test);
}

byte zox_tst_arrayd_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_arrayd_check(ecs* world) {
    const int d = 50;
    const entity e = zox_new();
    array_d_test c = (array_d_test) { 0 };
    initialize_array_d_test(&c, d);
    for (int i = 0; i < d; i++) {
        c.value[i] = (byte4) { (byte) i, 0, 0, 0 };
    }
    zox_set_ptr(e, array_d_test, c);    // copied in
    dispose_array_d_test(&c);
    const array_d_test* got = zox_get(e, array_d_test);
    zox_tst_check(got && got->length == d && got->value[d - 1].x == d - 1,
        "its array: length [%i] last [%i]", got ? got->length : -1, got ? got->value[d - 1].x : -1);
    // re-set over it: the old copy freed, the new one kept
    c = (array_d_test) { 0 };
    initialize_array_d_test(&c, 20);
    c.value[0] = (byte4) { 250, 0, 0, 0 };
    zox_set_ptr(e, array_d_test, c);    // copied in
    dispose_array_d_test(&c);
    got = zox_get(e, array_d_test);
    zox_tst_check(got && got->length == 20 && got->value[0].x == 250,
        "re-set: length [%i] first [%i]", got ? got->length : -1, got ? got->value[0].x : -1);
    zox_delete(e);
    zox_tst_check(!zox_alive(e), "delete: still alive");
    // the mass case, its arrays freed by the dtor (a leak fails the memory build)
    const int n = 1000;
    entity es[n];
    for (int i = 0; i < n; i++) {
        es[i] = zox_new();
        array_d_test m = (array_d_test) { 0 };
        initialize_array_d_test(&m, d);
        m.value[0] = (byte4) { (byte) i, 0, 0, 0 };
        zox_set_ptr(es[i], array_d_test, m);    // copied in
        dispose_array_d_test(&m);
    }
    for (int i = 0; i < n; i++) {
        zox_delete(es[i]);
    }
    zox_tst_check(!zox_alive(es[0]), "the mass delete left entities alive");
}
