void skeleton3_render_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    entity rmaterial = transparent_meshes ? material_bonet : material_bone;
    if (!zox_valid(rmaterial)) {
#ifndef zox_headless
        zox_loge("(skeleton3_render_system) Bone Material Invalid");
#endif
        return;
    }
    byte has_set_material = 0;
    guint material_link = zox_getv(rmaterial, MaterialGPULink);
    const MaterialBone* material_attributes = zox_get(rmaterial, MaterialBone);
    zox_sys_begin();
    zox_sys_in(MeshIndicies);
    zox_sys_in(MeshGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_in(BoneIndexGPULink);
    zox_sys_in(TransformMatrix);
    zox_sys_in(RenderDisabled);
    camera_filtering_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshIndicies, indicies);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(ColorsGPULink, colors);
        zox_sys_i(BoneIndexGPULink, bone_indicies);
        zox_sys_i(TransformMatrix, matrix);
        zox_sys_i(RenderDisabled, disabled);
        // a gpu mesh (bones/sys/skeleton_gpu.c) has its count, its cpu arrays empty
        const byte gpu = zox_has(e, GpuMesh);
        const int count = gpu ? mesh_index_count(world, e) : indicies->length;
        if (disabled->value || !count) {
            continue;
        }
        // NOTE: Skeleton meshes use their parent characters bones
        entity skeleton = zox_get_parent(world, e);
        if (!zox_valid(skeleton) || !zox_has(skeleton, BoneLinks)) {
            continue;
        }
        const BoneLinks* bones = zox_get(skeleton, BoneLinks);
        if (!bones->length) {
            continue;
        }
//#ifdef zox_safety_checks
        if (!mesh->value.x ||
            !mesh->value.y ||
            !colors->value ||
            !bone_indicies->value)
        {
            // zox_loge("Skeleton Mesh invalid GPU Links [%s]", zox_getn(e));
            continue;
        }
//#endif
        camera_filtering_check();
        if (!has_set_material) {
            has_set_material = 1;
            if (transparent_meshes) {
                zox_gpu_enable_blend();
                zox_gpu_disable_culling();
            } /*else {
                zox_gpu_disable_blend();
            }*/
            zox_gpu_material(material_link);
            // zox_gpu_float4x4(material_attributes->camera_matrix, render_camera_matrix);
            zox_gpu_float(material_attributes->paint_weights, paint_weights);
            if (!transparent_meshes) {  // bonet.frag writes no mask
                outline_mask_begin(material_attributes->outline);
            }
        }
        // its character's light (characters3/sys/light.c), 1 without one
        const entity owner = zox_get_parent(world, skeleton);
        zox_gpu_float(material_attributes->brightness, zox_valid(owner) && zox_has(owner, Brightness) ? zox_getv(owner, Brightness) : 1);
        zox_gpu_float(material_attributes->block_brightness, zox_valid(owner) && zox_has(owner, BlockBrightness) ? zox_getv(owner, BlockBrightness) : 0);
        // get local bone matrix, local to transform
        // Cache bone data to send to GPU
        float4x4 inverse = float4x4_inverse(matrix->value);
        float4x4 transforms[bones->length];
        float3 bone_positions[bones->length];
        for (int j = 0; j < bones->length; j++) {
            entity bone = bones->value[j];
#ifdef zox_safety_checks
            if (!zox_valid(bone)) {
                zox_loge("Bone at [%i] is invalid on Skeleton [%s]", j, zox_get_name(e));
                continue;
            }
#endif
            // Idk whats going on here
            if (!zox_has(bone, TransformMatrix)) {
                // zox_loge("Bone at [%s] has no TransformMatrix on Skeleton [%s]", zox_getn(bone), zox_getn(e));
                continue;
            }
            float4x4 bone_matrix = zox_getv(bone, TransformMatrix);
            transforms[j] = float4x4_multiply(bone_matrix, inverse);
            bone_positions[j] = zox_getv(bone, BonePosition);
        }
        float4x4 mvp_matrix = float4x4_multiply(
            matrix->value,
            render_camera_matrix);
        zox_gpu_float4x4(
            material_attributes->mvp_matrix,
            mvp_matrix);
        zox_gpu_float4x4_array(material_attributes->bone_matrix, transforms, bones->length);
        zox_gpu_float3_array(material_attributes->bone_positions, bone_positions, bones->length);
        zox_gpu_array_buffer_byte4(material_attributes->bone_index, bone_indicies->value);
        zox_gpu_bind_buffer_element(mesh->value.x);
        if (gpu) {
            // the compute shader's: vec4 vertices, rgba8 colours
            zox_gpu_array_buffer_float3_stride(material_attributes->vertex_position, mesh->value.y, sizeof(float4));
            zox_gpu_array_buffer_byte4(material_attributes->vertex_color, colors->value);
        } else {
            opengl_enable_vertex_buffer(material_attributes->vertex_position, mesh->value.y);
            opengl_enable_color_buffer(material_attributes->vertex_color, colors->value);
        }
        // zox_gpu_float4x4(material_attributes->transform_matrix, matrix->value);
        zox_gpu_render3(count);
        zox_drawn_skeleton_meshes++;
    }
    if (has_set_material) {
        zox_gpu_disable_attribute(material_attributes->vertex_color);
        zox_gpu_disable_attribute(material_attributes->vertex_position);
        zox_gpu_reset_mesh();
        outline_mask_end();
        zox_disable_material();
        if (transparent_meshes) {
            zox_gpu_disable_blend();
            zox_gpu_enable_culling();
        }
    }
    zox_sys_on_end();
} zoxd_system(skeleton3_render_system);
