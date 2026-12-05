// gives new meshes their gpu links; while the gpu is lost (a dispose: android's context, a minimise), records each
// skipped initialization in its disposed list so the restore gives that entity its buffers (tst gpu_restore_pending)
byte dbg_initialize_mesh = 0;

void initialize_mesh_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0 || dbg_initialize_mesh;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(MeshGPULink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(MeshGPULink, mesh);
        if (rendering) {
            mesh->value = spawn_gpu_mesh_buffers();
        } else if (did_dispose_resources) {
            zox_disposed_add(&disposed_meshes, e);
        }
        if (dbg_log) {
            zox_log("Mesh Initialized on GPU [%s]", zox_getn(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(initialize_mesh_system);

void initialize_mesh_uvs_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = dbg_initialize_mesh || 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(UvsGPULink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(UvsGPULink, uvs);
        if (rendering) {
            uvs->value = zox_gpu_create_buffer();
        } else if (did_dispose_resources) {
            zox_disposed_add(&disposed_uvs, e);
        }
        if (dbg_log) {
            zox_log("Mesh UVs Initialized on GPU [%s]", zox_getn(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(initialize_mesh_uvs_system);

void initialize_mesh_colors_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = dbg_initialize_mesh || 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ColorsGPULink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ColorsGPULink, colors);
        if (rendering) {
            colors->value = zox_gpu_create_buffer();
        } else if (did_dispose_resources) {
            zox_disposed_add(&disposed_colors, e);
        }
        if (dbg_log) {
            zox_log("Mesh Colors Initialized on GPU [%s]", zox_getn(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(initialize_mesh_colors_system);

void initialize_mesh_texture_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0 || dbg_initialize_mesh;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(TextureGPULink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(TextureGPULink, texture);
        if (rendering) {
            texture->value = spawn_gpu_texture_buffer();
            zox_gpu_clear_texture_rgba(texture->value);
        } else if (did_dispose_resources) {
            zox_disposed_add(&disposed_textures, e);
        }
        if (dbg_log) {
            zox_log("Mesh Texture Initialized on GPU [%s] -> [%i]",
                zox_getn(e),
                texture->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(initialize_mesh_texture_system);

