// Test block fixtures: explicit blocks and textures without realm generation
//  - a manager is a bare realm with BlockLinks; blocks have set indices, materials and static single textures
//  - the one-tile tilemap is filled and mapped directly, including gpu meshing's 24 UV corners
//  - later modules' fixtures can spawn only the block data they use instead of searching a generated realm
entity zox_tst_blocks_manager(ecs* world) {
    const entity realm = zox_ins(world, prefab_realm);
    zox_setv(realm, BlockLinks, 0);
    return realm;
}

entity zox_tst_blocks_texture(ecs* world, entity block, color fill) {
    const int2 size = int2_single(4);
    const entity texture = spawn_texture(world, prefab_texture, size);
    zox_setv(texture, GenerateTexture, 0);
    zox_set_parent(world, texture, block);
    zox_link(world, texture, BlockLink, block);
    TextureData data = { 0 };
    initialize_TextureData(&data, size.x * size.y);
    generate_texture_fill(data.value, size, fill);
    zox_set_ptr(texture, TextureData, data);
    dispose_TextureData(&data);
    return texture;
}

entity zox_tst_blocks_add(ecs* world, entity manager, byte material, color fill) {
    const entity block = zox_ins(world, prefab_block);
    zox_set_parent(world, block, manager);
    BlockLinks* blocks = zox_getm(manager, BlockLinks);
    add_to_BlockLinks(blocks, block);
    zox_setv(block, BlockIndex, blocks->length);
    zox_setv(block, BlockMaterial, material);
    zox_setv(block, BlockModel, zox_block_solid);
    zox_setv(block, BlockCollider, block_material_liquid(material) ? zox_block_air : zox_block_solid);
    zox_setv(block, BlockLightPass, block_material_liquid(material) ? 1 : 0);
    if (block_material_liquid(material)) {
        zox_setv(block, BlockWaterLevel, zox_water_level_source);
    }
    zox_add(block, BlockBaked);
    zox_add(block, SingleTextureBlock);
    zox_tst_blocks_texture(world, block, fill);
    return block;
}

entity zox_tst_blocks_tilemap(ecs* world, entity manager) {
    if (!zox_valid(shader_textured3D) || !zox_getv(shader_textured3D, ShaderGPULink).x) {
        return 0;
    }
    const entity tilemap = spawn_tilemap(world, prefab_tilemap, manager);
    zox_link(world, manager, Tilemap, tilemap);
    const BlockLinks* blocks = zox_get(manager, BlockLinks);
    if (!blocks->length) {
        return tilemap;
    }
    const entity block = blocks->value[0];
    entity textures[1];
    const uint count = zox_get_children_by_id(world, block, textures, 1, zox_id(Texture));
    if (count) {
        zox_link(world, tilemap, TilemapTextureLinks, textures[0]);
    }
    const int2 size = int2_single(4);
    zox_setv(tilemap, TilemapSize, int2_one);
    zox_setv(tilemap, TextureSize, size);
    zox_setv(tilemap, GenerateTexture, 0);
    TextureData data = { 0 };
    initialize_TextureData(&data, size.x * size.y);
    generate_texture_fill(data.value, size, color_white);
    zox_set_ptr(tilemap, TextureData, data);
    dispose_TextureData(&data);
    TilemapUVs uvs = { 0 };
    initialize_TilemapUVs(&uvs, blocks->length * 6 * 4);
    for (int b = 0; b < blocks->length; b++) {
        for (byte f = 0; f < 6; f++) {
            for (byte k = 0; k < 4; k++) {
                uvs.value[(b * 6 + f) * 4 + k] = voxel_face_uvs[f][k];
            }
        }
    }
    zox_set_ptr(tilemap, TilemapUVs, uvs);
    dispose_TilemapUVs(&uvs);
    zox_add(tilemap, TextureDirty);
    return tilemap;
}
