/**
 *  Shapes
 *
 *      - Simple data about shapes
 *      - Debugging tools to visualize them with lines
 *
 * */
#include "path.c"
#include "shapes2/_.c"
#include "shapes3/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_shapes(ecs* world) {
    zox_module(shapes);
    zox_add_module(shapes2);
    zox_add_module(shapes3);
#ifdef zox_tests
    zox_tsts_shapes();
#endif
}
