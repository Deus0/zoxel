// #include "printer.c"
#include "lines.c"
// #include "sides.c"
#include "refresh.c"

void set_light_debug_systems(ecs* world, byte enabled) {
    zox_debug_lights = enabled;
    zox_set_enabled(light_octree_debug_system, enabled);
}

void zoxd_systems_light3_debug(ecs* world) {
    zox_system_1(
        light_octree_debug_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [in] blocks.BlockScale,
        [in] rendering.RenderDistance,
        [in] chunks3.ChunkPosition,
        [in] chunks3.VoxelNode,
        [in] lights3.LightOctree,
        [in] rendering.RenderDepth,
        [none] chunks.Chunk,
    );
    set_light_debug_systems(world, zox_debug_lights);
}