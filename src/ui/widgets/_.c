color icon_label_fill = color_white;
color icon_label_outline = color_gray;

#include "set/_.c"
#include "com/_.c"
#include "dat/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_widgets(ecs* world) {
    zox_module(widgets);
    zox_components_widgets(world);
    take_input_device(world, zox_id(MapText), zox_id(Keyboard), 30);
    zox_systems_widgets(world);
    zox_events_widgets(world);
    zox_styles_widgets(world);
    spawn_workspace_styles(world);
    spawn_prefabs_widgets(world);
    spawn_fold_arrow_textures(world);
#ifdef zox_tests
    zox_tsts_widgets();
#endif
}