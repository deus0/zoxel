#include "texture_size.c"
#include "texture_size_generate.c"
#include "element_begin.c"
#include "settings.c"
#include "auto_hide.c"

void zox_systems_elements(ecs *world) {
    zox_system_1(
        auto_hide_system,
        zoxp_spawn,
        [in] AutoHide,
        [in] AutoHideTime
    );
    zox_system(
        texture_size_system,
        zoxp_update,
        [in] layouts.LayoutSize,
        [out] rendering.TextureSize,
        [none] textures.FixToLayout,
        [none] layouts.LayoutSizeUpdate,
    );
    zox_system(
        texture_size_generate_system,
        zoxp_update,
        [none] layouts.LayoutSizeUpdate,
    );
    // its settings: spawned on the app, applied when one changes (needs prefab_app)
    ui_settings_events(world);
}
