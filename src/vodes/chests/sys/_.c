#include "lid.c"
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
