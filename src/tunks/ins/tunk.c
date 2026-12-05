// TODO: Add quadtree data and chunk2 tag
entity spawn_tunk(
    ecs* world,
    entity prefab,
    entity terrain,
    entity region,
    int2 position,
    byte distance,
    byte lod)
{
    zox_instance(prefab);
    {
        char name[32];
        sprintf(name, "tunk_%ix%i", position.x, position.y);
        zox_name(name);
    }
    zox_setv(e, TunkPosition, position);
    zox_setv(e, RenderDistance, distance);
    zox_setv(e, RenderDepth, lod);
    zox_setv(e, TunkLod, lod);
    zox_set_parent(world, e, terrain);
    zox_link(world, e, RegionLink, region);
    return e;
}
