float name_trail_offset = 0.12f;
// puts a character somewhere, not a move: its Position3D and its Placed event (xr's view goes with it, no lead)
static inline void place_character(ecs* world, entity e, float3 position) {
    zox_setv(e, Position3D, position);
    zox_add(e, Placed);
}

#include "character_io.c"
#include "debug.c"
