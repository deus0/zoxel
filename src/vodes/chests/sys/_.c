#include "lid.c"
#include "parts.c"
#include "use.c"
#include "window.c"

void zox_systems_chests(ecs* world) {
    zox_system(
        chest_lid_system,
        zoxp_update,
        [in] chests.ChestOpen,
        [in] chests.ChestRestPosition,
        [in] chests.ChestRestRotation,
        [in] chests.ChestScale,
        [in] rendering.Brightness,
        [in] rendering.BlockBrightness,
        [out] chests.ChestSwing,
        [out] core.Invisible,
    );
    // main thread: spawns its parts
    zox_system_1(
        chest_parts_system,
        zoxp_update,
        [in] chests.ChestOpen,
    );
    zox_system(
        chest_part_mask_system,
        zoxp_update,
        [in] chunks3.CloneVox,
        [in] chests.ChestPart,
        [in] chunks.NodeDepth,
        [out] chests.ChestPartMasked,
        [out] chunks3.VoxelNode,
    );
    // main thread: spawns windows, plays sounds
    zox_system_1(
        chest_use_system,
        zoxp_update,
        [in] chests.ChestUseBlock,
        [none] chests.ChestUse,
    );
    // main thread: pops windows out, plays sounds
    zox_system_1(
        chest_window_system,
        zoxp_update,
        [in] chests.ChestUseBlock,
        [none] chests.ChestWindow,
    );
}
