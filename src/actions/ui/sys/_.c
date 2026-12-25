#include "castbar.c"
#include "lit.c"

void zox_systems_actions_ui(ecs* world) {
    zox_system(
        action_lit_system,
        zoxp_update,
        [in] interactions.ActiveState,
        [in] ui.ElementFillColor,
        [in] ui.ElementOutlineColor,
        [out] rendering.FillColor,
        [out] rendering.OutlineColor,
        [none] ActionFrame
    );
    // main thread: it sets text
    zox_system_1(
        castbar_system,
        zoxp_spawn,
        [out] CastAction,
        [out] ui.BarLevel,
        [none] Castbar
    );
}
