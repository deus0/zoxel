byte font_texture_min_size = 16;

#include "set/_.c"
#include "com/_.c"
#include "dat/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "io/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_glyphs(ecs* world) {
    zox_module(glyphs);
    zox_components_zigels(world);
    zox_systems_zigels(world);
#ifdef zox_tests
    zox_tsts_glyphs();
#endif
    zox_spawn_prefabs_zigels(world);
    spawn_file_type_fonts(world);
    zox_on_add(font_file_initialize_event, [none] glyphs.FontFile, [none] core.Initialize);
    zox_on_add(font_file_loaded_event, [none] glyphs.FontFile, [none] saves.Loaded);
}
