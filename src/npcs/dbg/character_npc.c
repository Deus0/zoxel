// todo: pass player entity through here
entity zox_tst_character3_npc;

// TODO: Debug inspector for placement chunk, just to check its added to entities there
// TODO: Remove InstanceLink, just use ModelLink and RendererInstance Tag
// TODO: ChunkLink didn't seem to update, create an initial ChunkLinked state so it makes sure to update, remove -666, -666, -666 thingo

void zox_tst_spawn_character3_npc(
    ecs *world,
    ClickEventData data)
{
    if (zox_valid(zox_tst_character3_npc)) {
        zox_log("Cleaning Test [zox_tst_character3_npc]");
        zox_delete(zox_tst_character3_npc);
        zox_tst_character3_npc = 0;
        return;
    }
    entity player = zox_valid(data.clicker) ? data.clicker : dbg_player;
    entity character = zox_get_link(world, player, CharacterLink);
    if (!zox_valid(character)) {
        zox_logw("No Player Character.");
        return;
    }
    entity terrain = zox_get_link(world, character, TerrainLink);
    if (!zox_valid(terrain)) {
        return;
    }
    entity realm = zox_get_link(world, terrain, RealmLink);
    if (!zox_valid(realm)) {
        return;
    }
    entity prefab = prefab_character3_npc;
    float3 sposition = zox_getv(character, Position3D);
    float4 srotation = zox_getv(character, Rotation3D);
    entity characters[zox_realm_characters_max];
    const uint characters_count = zox_get_links(
        world,
        realm,
        CharacterLinks,
        characters,
        zox_realm_characters_max);
    if (!characters_count) {
        zox_logw("Realm has no characters.");
        return;
    }
    lint seed = rand_range(0, 10000);
    uint mindex = rand_range(0, characters_count - 1);
    entity meta = characters[mindex];
    // entity model = zox_get_link(world, meta, ModelLink);
    // cchar name[64]; // = "TS-G391";
    // csprintf(name, "TS-G%lu", seed);
    // char* name = generate_name();
    zox_log("Running Test: Spawn [character3_npc]");
    zox_log("   - Meta [%s:%i]:[%lu]",
        zox_get_name(meta),
            mindex,
            seed);
    entity e = spawn_character3(
        world,
        prefab,
        realm,
        terrain,
        seed,
        0,
        0,
        sposition,
        srotation,
        "minion");
    zox_tst_character3_npc = e;
    inspect_entity(world, e);
}
