#include "colors.c"
#include "fill.c"
#include "paint.c"
#include "sprinkle.c"
#include "merge.c"
#include "size.c"
#include "end.c"
#include "settings.c"
#include "renderer_lod.c"
#include "crack.c"

void zox_systems_models(ecs* world) {
    // writes its own octree (locked), reads its model's
    zox_system(
        vox_crack_system,
        zoxp_octree_write,
        [in] textures.VoxCracks,
        [in] models.ModelFrameTarget,
        [in] core.Rate,
        [in] core.Count,
        [in] core.Seed,
        [in] blocks.BlockCrumble,
        [in] chunks3.CloneVox,
        [in] chunks.NodeDepth,
        [out] models.ModelFrame,
        [out] animations.AnimationStart,
        [out] chunks3.VoxelNode,
        [out] colorz.ColorRGBs,
    );
    zox_system(
        renderer_lod_system,
        zoxp_update,
        [in] rendering.RenderDepthDirty,
        [in] rendering.RenderDepth,
    );
    zox_system(
        model_size_node_system,
        zoxp_update,
        [out] core.Seed,
        [out] models.ModelSize,
        [none] nodes.NodeRun,
        [none] models.ModelRun,
        [none] core.Begin,
    );
    zox_system(
        fill_model_node_system,
        zoxp_update,
        [in] models.ModelSize,
        [none] nodes.NodeRun,
        [none] models.ModelRun,
        [none] core.Begin,
    );
    zox_system(
        paint_model_node_system,
        zoxp_update,
        [in] models.ModelSize,
        [none] nodes.NodeRun,
        [none] models.ModelRun,
        [none] core.Begin,
    );
    zox_system(
        sprinkle_model_node_system,
        zoxp_update,
        [in] models.ModelSize,
        [none] nodes.NodeRun,
        [none] models.ModelRun,
        [none] core.Begin,
    );
    zox_system(
        model_end_node_system,
        zoxp_update,
        [none] nodes.NodeRun,
        [none] models.ModelRun,
        [none] core.Begin,
    );
    zox_system(
        colors_model_node_system,
        zoxp_update,
        [out] core.Seed,
        [none] nodes.NodeRun,
        [none] models.ModelRun,
        [none] core.Begin,
    );
    // its settings: spawned on the app, applied when one changes (needs prefab_app)
    add_hook_spawn_prefabs(models_settings_events);
}
