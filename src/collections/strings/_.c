// Text conversions, string helpers and text-component support, shared without renderer dependencies
#include "dat/zascii.c"
#include "dat/strings.c"
#include "fun/convert_from_ascii.c"
#include "fun/convert_to_ascii.c"
#include "fun/names.c"
#include "fun/zext.c"
#include "fun/reflect.c"
#include "fun/strings.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void dispose_strings(ecs* world, void* ctx) {
    (void) world;
    (void) ctx;
    dispose_component_ids_text();
}

void import_strings(ecs* world) {
    zox_module(strings);
    initialize_component_ids_text();
    zox_module_dispose(dispose_strings);
#ifdef zox_tests
    zox_tsts_strings();
#endif
}
