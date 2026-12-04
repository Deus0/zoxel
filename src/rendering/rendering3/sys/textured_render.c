// draws a textured mesh with its material: alpha its see through ones' (MaterialTextured3D's alpha, -1 none)
static inline void textured3_draw(float4x4 matrix, guint2 mesh, guint uvs, guint colors, int indicies, guint material,
    guint texture, const MaterialTextured3D* attributes, float alpha)
{
    zox_gpu_material(material);
    zox_gpu_bind_texture(texture);
    zox_gpu_float4x4(attributes->mvp_matrix, float4x4_multiply(matrix, render_camera_matrix));
    zox_gpu_float(attributes->brightness, 1);
    if (attributes->alpha >= 0) {
        zox_gpu_float(attributes->alpha, alpha);
    }
    zox_gpu_bind_buffer_element(mesh.x);
    opengl_enable_vertex_buffer(attributes->vertex_position, mesh.y);
    opengl_enable_uv_buffer(attributes->vertex_uv, uvs);
    opengl_enable_color_buffer(attributes->vertex_color, colors);
    zox_gpu_render3(indicies);
    zox_gpu_disable_attribute(attributes->vertex_color);
    zox_gpu_disable_attribute(attributes->vertex_uv);
    zox_gpu_disable_attribute(attributes->vertex_position);
    zox_gpu_reset_mesh();
    zox_gpu_reset_texture();
    zox_disable_material();
}

// World Items / cube textured
// NOTE: For Unique Materials on a Mesh
void textured_render_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    byte dbg_gl = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TransformMatrix);
    zox_sys_in(MeshGPULink);
    zox_sys_in(UvsGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_in(MeshIndicies);
    zox_sys_in(RenderDisabled);
    zox_sys_in(MaterialGPULink);
    zox_sys_in(TextureGPULink);
    zox_sys_in(MaterialTextured3D);
    camera_filtering_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDisabled, disabled);
        zox_sys_i(TransformMatrix, matrix);
        zox_sys_i(MeshIndicies, indicies);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(MaterialGPULink, material);
        zox_sys_i(TextureGPULink, texture);
        zox_sys_i(UvsGPULink, uvs);
        zox_sys_i(ColorsGPULink, colors);
        zox_sys_i(MaterialTextured3D, attributes);
        if (disabled->value || !indicies->length || (zox_has(e, MeshRenderCount) && !zox_getv(e, MeshRenderCount))) {
            if (dbg_log >= 2) {
                zox_log("Invisible Mesh [%s]",
                    zox_getn(e));
            }
            continue;
        }
        if (!material->value ||
            !texture->value ||
            !mesh->value.x ||
            !mesh->value.y ||
            !uvs->value ||
            !colors->value
        ) {
            continue;
        }
        camera_filtering_check();
        textured3_draw(matrix->value, mesh->value, uvs->value, colors->value, indicies->length, material->value,
            texture->value, attributes, 1);
        if (dbg_gl) {
            if (check_opengl_error_unlogged()) {
                zox_loge("textured_render_system");
            }
        }
        if (dbg_log) {
            float3 position = matrix_to_position(matrix->value);
            zox_log("Rendering Mesh [%s] at [%fx%fx%f] - Triangles [%i]",
                zox_getn(e),
                position.x,
                position.y,
                position.z,
                indicies->length);
            zox_log("   - GPU: Mesh [%ix%i] UVs [%i] Colors [%i] Texture [%i]",
                mesh->value.x,
                mesh->value.y,
                uvs->value,
                colors->value,
                texture->value);
            zox_log("   - Attributes: %i %i %i",
                attributes->vertex_position,
                attributes->vertex_uv,
                attributes->vertex_color);
        }
    }
    zox_sys_on_end();
} zoxd_system(textured_render_system);

// see through textured meshes (TransparentMesh: a block's textured cracks): after the solid things and the sky,
//  blended, their Alpha (cracks fading once their block breaks)
void textured_transparent_render_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TransformMatrix);
    zox_sys_in(MeshGPULink);
    zox_sys_in(UvsGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_in(MeshIndicies);
    zox_sys_in(RenderDisabled);
    zox_sys_in(MaterialGPULink);
    zox_sys_in(TextureGPULink);
    zox_sys_in(MaterialTextured3D);
    zox_sys_in(Alpha);
    camera_filtering_begin();
    byte blending = 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDisabled, disabled);
        zox_sys_i(TransformMatrix, matrix);
        zox_sys_i(MeshIndicies, indicies);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(MaterialGPULink, material);
        zox_sys_i(TextureGPULink, texture);
        zox_sys_i(UvsGPULink, uvs);
        zox_sys_i(ColorsGPULink, colors);
        zox_sys_i(MaterialTextured3D, attributes);
        zox_sys_i(Alpha, alpha);
        if (disabled->value || !indicies->length || alpha->value <= 0 || !material->value || !texture->value ||
            !mesh->value.x || !mesh->value.y || !uvs->value || !colors->value)
        {
            continue;
        }
        camera_filtering_check();
        if (!blending) {
            zox_gpu_enable_blend();
            blending = 1;
        }
        textured3_draw(matrix->value, mesh->value, uvs->value, colors->value, indicies->length, material->value,
            texture->value, attributes, alpha->value);
    }
    if (blending) {
        zox_gpu_disable_blend();
    }
    zox_sys_on_end();
} zoxd_system(textured_transparent_render_system);
