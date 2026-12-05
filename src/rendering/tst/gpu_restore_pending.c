// tst: gpu_restore_pending, initialization finishes while the gpu is disposed, as Android chunk loading does
//  - covers a mesh already initializing at disposal and one spawned afterward; both Initialize tags still go
//  - the initialize systems record the skipped entities, and restore makes exactly those zero links
//  - run: bash bsh/tst.sh gpu_restore_pending
entity zox_tst_grp_mesh = 0;
entity zox_tst_grp_spawned = 0;
byte zox_tst_grp_stage = 0;
byte zox_tst_grp_missed = 0;

byte zox_tst_gpu_restore_pending_ready(ecs* world) {
    zox_tst_progress(zox_tst_grp_stage);
    if (zox_tst_grp_stage == 0) {
        zox_tst_grp_mesh = zox_ins(world, prefab_mesh3);
        zox_tst_grp_stage = 1;
        return 0;
    }
    if (!zox_valid(zox_tst_grp_mesh)) {
        return 1;
    }
    if (zox_tst_grp_stage == 1) {
        if (!zox_has(zox_tst_grp_mesh, Initialize)) {
            return 0;
        }
        opengl_dispose_resources(world);
        zox_tst_grp_spawned = zox_ins(world, prefab_mesh3);
        zox_tst_grp_stage = 2;
        return 0;
    }
    if (zox_tst_grp_stage == 2) {
        if (zox_has(zox_tst_grp_mesh, Initialize) || !zox_valid(zox_tst_grp_spawned) ||
            zox_has(zox_tst_grp_spawned, PreInitialize) || zox_has(zox_tst_grp_spawned, Initialize))
        {
            return 0;
        }
        zox_tst_grp_missed = !zox_getv(zox_tst_grp_mesh, MeshGPULink).x &&
            !zox_getv(zox_tst_grp_mesh, ColorsGPULink) &&
            !zox_getv(zox_tst_grp_spawned, MeshGPULink).x && !zox_getv(zox_tst_grp_spawned, ColorsGPULink);
        opengl_restore_resources(world);
        zox_tst_grp_stage = 3;
        return 0;
    }
    return 1;
}

void zox_tst_gpu_restore_pending_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_grp_stage == 3 && zox_valid(zox_tst_grp_mesh) && zox_valid(zox_tst_grp_spawned),
        "the pending meshes didn't initialize");
    zox_tst_check(zox_tst_grp_missed, "the test didn't finish both initializations with the gpu suspended");
    const entity meshes[] = { zox_tst_grp_mesh, zox_tst_grp_spawned };
    for (byte i = 0; i < 2; i++) {
        if (!zox_valid(meshes[i])) {
            continue;
        }
        const guint2 mesh = zox_getv(meshes[i], MeshGPULink);
        zox_tst_check(mesh.x && mesh.y, "restored pending mesh [%i] buffers are [%u:%u]", i, mesh.x, mesh.y);
        zox_tst_check(zox_getv(meshes[i], ColorsGPULink), "restored pending mesh [%i] has no colours buffer", i);
    }
}
