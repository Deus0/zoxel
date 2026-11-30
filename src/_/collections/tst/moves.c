// tst: arrayd_moves, queue_moves, allocated components keep their data and free old storage through ecs table moves
//  - bare entities move between tables by adding and removing tags, repeatedly; no game, realm or renderer
//  - arrayd's and queue's move hooks used to overwrite a live destination without freeing it (humanoid mesh arrays)
//  - contents are checked on every platform; heap growth on glibc, leak sanitizers elsewhere
//  - run: bash bsh/tst.sh arrayd_moves / queue_moves
zox_tag(TstMoveA);
zox_tag(TstMoveB);
zoxc_queue(queue_move_test, byte4, 16)

#if defined(__GLIBC__) && !defined(__SANITIZE_ADDRESS__)
#include <malloc.h>
#define zox_tst_move_heap_available 1
static inline lint zox_tst_move_heap() {
    return (lint) mallinfo2().uordblks;
}
#else
#define zox_tst_move_heap_available 0
static inline lint zox_tst_move_heap() {
    return 0;
}
#endif

#define zox_tst_move_entities 32
#define zox_tst_move_warmups 2
#define zox_tst_move_rounds 8
#define zox_tst_move_slack (64 * 1024)

void zox_components_tst_moves(ecs* world) {
    zoxd_tag(TstMoveA);
    zoxd_tag(TstMoveB);
    zoxd_queue(queue_move_test);
}

static inline void zox_tst_move_tags(ecs* world, entity e, int step) {
    if (step & 1) {
        zox_remove(e, TstMoveA);
        zox_add(e, TstMoveB);
    } else {
        zox_remove(e, TstMoveB);
        zox_add(e, TstMoveA);
    }
}

static inline void zox_tst_arrayd_move_round(ecs* world) {
    entity entities[zox_tst_move_entities];
    int wrong = 0;
    for (int i = 0; i < zox_tst_move_entities; i++) {
        const entity e = entities[i] = zox_new();
        array_d_test value = { 0 };
        initialize_array_d_test(&value, 256);
        for (int j = 0; j < value.length; j++) {
            value.value[j] = (byte4) { i, j, j >> 8, 77 };
        }
        zox_set_ptr(e, array_d_test, value);
        dispose_array_d_test(&value);
        for (int step = 0; step < 8; step++) {
            zox_tst_move_tags(world, e, step);
            const array_d_test* moved = zox_get(e, array_d_test);
            if (!moved || moved->length != 256 || moved->value[0].x != i || moved->value[255].y != 255 ||
                moved->value[255].w != 77)
            {
                wrong++;
            }
        }
    }
    for (int i = 0; i < zox_tst_move_entities; i++) {
        zox_delete(entities[i]);
    }
    zox_tst_check(!wrong, "[%i] arrays were lost or changed by table moves", wrong);
}

static inline void zox_tst_queue_move_round(ecs* world) {
    entity entities[zox_tst_move_entities];
    int wrong = 0;
    for (int i = 0; i < zox_tst_move_entities; i++) {
        const entity e = entities[i] = zox_new();
        zox_add(e, queue_move_test);
        queue_move_test* queue = zox_getm(e, queue_move_test);
        for (int j = 0; j < 8; j++) {
            a_queue_move_test(queue, (byte4) { i, j, 0, 99 });
        }
        for (int step = 0; step < 8; step++) {
            zox_tst_move_tags(world, e, step);
            const queue_move_test* moved = zox_get(e, queue_move_test);
            if (!moved || moved->count != 8 || moved->ptr[0].x != i || moved->ptr[7].y != 7 || moved->ptr[7].w != 99) {
                wrong++;
            }
        }
    }
    for (int i = 0; i < zox_tst_move_entities; i++) {
        zox_delete(entities[i]);
    }
    zox_tst_check(!wrong, "[%i] queues were lost or changed by table moves", wrong);
}

static inline void zox_tst_move_heap_check(ecs* world, const char* name, void (*round)(ecs*)) {
    for (int i = 0; i < zox_tst_move_warmups; i++) {
        round(world);
    }
    const lint before = zox_tst_move_heap();
    for (int i = 0; i < zox_tst_move_rounds; i++) {
        round(world);
    }
    const lint grew = zox_tst_move_heap() - before;
    zox_log("[tst] [metric] %s heap grew [%lld] over [%i] rounds", name, (long long) grew, zox_tst_move_rounds);
    if (zox_tst_move_heap_available) {
        zox_tst_check(grew < zox_tst_move_slack, "%s heap grew [%lld] over [%i] rounds", name, (long long) grew,
            zox_tst_move_rounds);
    }
}

void zox_tst_arrayd_moves_check(ecs* world) {
    zox_tst_move_heap_check(world, "arrayd_moves", zox_tst_arrayd_move_round);
}

void zox_tst_queue_moves_check(ecs* world) {
    zox_tst_move_heap_check(world, "queue_moves", zox_tst_queue_move_round);
}
