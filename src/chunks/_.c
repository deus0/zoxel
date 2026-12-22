/*
 * +----------------------------------------------------------+
 * | Zox Module: Chunks                                       |
 * |                                                          |
 * |  Generation - Octrees - Meshing - Spatial - Chunk State  |
 * |                                                          |
 * +----------------------------------------------------------+
 * */
byte zox_is_slow_updates = 1;
byte zox_chunks3_atomic_transitions = 1;
#include "com/_.c"
#include "chunks2/_.c"
#include "chunks3/_.c"

void import_chunks(ecs* world) {
    zox_module(chunks);
    zox_components_chunks(world);
    zox_add_module(chunks2);
    zox_add_module(chunks3);
}
