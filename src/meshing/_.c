#include "meshing2/_.c"

void import_meshing(ecs* world) {
    zox_module(meshing);
    zox_add_module(meshing2);
}
