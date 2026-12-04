entity spawn_render_texture(
    ecs *world,
    entity prefab,
    entity parent,
    float2 anchor,
    int2 position,
    int2 size,
    int2 texture_size,
    byte layer,
    entity camera,
    entity material)
{
    entity e = spawn_ui(
        world,
        prefab,
        parent,
        anchor,
        position,
        size,
        texture_size);
    zox_name("render_texture");
    if (!ui_is3D(world, parent)) {
        zox_setv(e, Layer, layer);  // a 3D one's is above its parent's (spawn_ui)
    }
    zox_link(world, e, MaterialLink, material);
    zox_set_link(world, camera, RenderTextureLink, e);
    zox_link(world, e, CameraLink, camera);
    return e;
}

entity spawn_game_render_texture(ecs* world, entity canvas, entity camera, int2 size, byte shared_material) {
    entity material = zox_game_render_texture_alpha ?
        material_render_texture_rgba :
        material_render_texture_rgb;
    if (!shared_material) {
        const entity shader = zox_get_link(world, material, ShaderLink);
        material = spawn_material_render_texture_from(world, shader, zox_getv(shader, ShaderGPULink));
    }
    entity e = spawn_render_texture(world, prefab_render_texture_screen, canvas, float2_centre, int2_zero, size,
        scale_viewport(size), 0, camera, material);
    if (!zox_game_render_texture_alpha) {
        zox_add(e, TextureRGB);
    }
    if (!shared_material) {
        zox_set_parent(world, material, e);
    }
    return e;
}
