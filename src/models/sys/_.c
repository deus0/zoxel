#include "colors.c"
#include "fill.c"
#include "wfc.c"
#include "sprinkle.c"
#include "paint.c"
#include "merge.c"
#include "size.c"
#include "end.c"
#include "block.c"
#include "block_patterns.c"
#include "settings.c"
#include "renderer_lod.c"
#include "crack.c"
#include "load.c"
#include "stack.c"

void zox_systems_models(ecs* world) {
    zox_system(
        vox_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] models.VoxFile,
        [none] saves.Loading,
    );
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
    // a model's graph run by its stack (sys/stack.c); prefabs' too (a realm part's models, its bodies' instances)
    zox_system_1(
        model_stack_system,
        zoxp_spawn,
        [out] models.ModelRun,
        [none] !models.GenerateWfc,
        [none] ?Prefab,
    );
    zox_system(
        model_wfc_system,
        zoxp_update,
        [in] models.ModelRun,
        [none] models.GenerateWfc,
        [none] ?Prefab,
    );
    // its settings: spawned on the app, applied when one changes (needs prefab_app)
    models_settings_events(world);
}
