entity big_old_particle_zone = 0;

void zox_dbg_spawn_particle_emitter(
    ecs *world,
    ClickEventData data)
{
    // max should be around 10k
    if (big_old_particle_zone) {
        zox_log("Deleting a big old particle zone");
        zox_delete(big_old_particle_zone);
        big_old_particle_zone = 0;
        return;
    }
    entity camera = zox_get_link(world, (zox_valid(data.clicker) ? data.clicker : dbg_player), CameraLink);
    float3 camera_position = zox_getv(camera, Position3D);
    int spawn_rate = 100;
    float3 bounds = float3_single(4);
    color pcolor = (color) { rand_range(0, 255), rand_range(0, 255), rand_range(0, 255), rand_range(0, 255) };
    zox_log("+ Spawning Particles [%ix%ix%ix%i",
        pcolor.r,
        pcolor.g,
        pcolor.b,
        pcolor.a);
    entity e = spawn_particle3D_emitter(
        world,
        0,
        spawn_rate,
        float3_scale(bounds, 2),
        pcolor);
    zox_setv(e, Position3D, camera_position);
    big_old_particle_zone = e;
    inspect_entity(world, e);
}
