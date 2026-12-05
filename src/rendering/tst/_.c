uint zox_tst_chunk_mesh_work = 0;

void zox_tst_chunk_mesh_work_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_tst_chunk_mesh_work += zox_has(it->entities[i], ChunkMesh);
    }
}

#include "gpu_restore.c"
#include "gpu_links.c"
#include "gpu_restore_game.c"
#include "gpu_restore_pending.c"
#include "chunk_order.c"

void zox_tsts_rendering(ecs* world) {
    zox_on_add(zox_tst_chunk_mesh_work_event, [none] rendering.MeshDirty);
    zox_tst_add("gpu_restore", zox_tst_gpu_restore_ready, zox_tst_gpu_restore_check, 120);
    zox_tst_set_setup("gpu_restore", NULL, 1);
    zox_tst_add("gpu_links", zox_tst_gpu_links_ready, zox_tst_gpu_links_check, 30);
    zox_tst_set_setup("gpu_links", zox_tst_level_setup, 0);
    zox_tst_add("gpu_restore_game", zox_tst_gpu_restore_game_ready, zox_tst_gpu_restore_game_check, 120);
    zox_tst_set_setup("gpu_restore_game", zox_tst_level_setup, 0);
#ifdef zox_android
    zox_tst_add("gpu_restore_android", zox_tst_gpu_restore_game_ready, zox_tst_gpu_restore_game_check, 120);
    zox_tst_set_setup("gpu_restore_android", zox_tst_level_setup, 0);
    zox_tst_set_game("gpu_restore_android");
#endif
    zox_tst_add("gpu_restore_pending", zox_tst_gpu_restore_pending_ready, zox_tst_gpu_restore_pending_check, 30);
    zox_tst_set_setup("gpu_restore_pending", NULL, 1);
    zox_tst_add("chunk_order", zox_tst_chunk_order_ready, zox_tst_chunk_order_check, 30);
}
