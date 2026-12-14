byte zox_log_tooltips = 0;
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/gone.c"
#include "tst/back_to_back.c"
#include "tst/beside3.c"
#endif

void import_tooltips(ecs* world) {
    zox_module(tooltips);
    zox_components_tooltips(world);
    zox_systems_tooltips(world);
    const entity tooltip = spawn_element_style(world, zox_id(Tooltip), color_white, color_black);
    set_style_fonts(world, tooltip, color_black, color_white);
#ifdef zox_tests
    zox_tsts_tooltip_gone(world);
    zox_tsts_tooltip_back_to_back(world);
    zox_tsts_tooltip3_beside();
#endif
}
