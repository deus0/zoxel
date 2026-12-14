/**
 *  Shapes2
 *
 *      - 2D shapes, as shapes3: boxes and circles, unions of them, scaled outputs of them (an input link)
 *      - in fractions of what they're drawn on (a texture), drawn as each pixel's depth in from their edge
 *
 * */
#include "com/_.c"
#include "fun/_.c"
#include "ins/_.c"

void import_shapes2(ecs* world) {
    zox_module(shapes2);
    zox_components_shapes2(world);
}
