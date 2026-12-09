
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"

void import_chunks2(ecs* world) {
    zox_module(chunks2);
    zox_components_chunks2(world);
    spawn_prefabs_chunks2(world);
}
