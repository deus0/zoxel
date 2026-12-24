#include "link.c"

// a portal's rectangle, where it is now
static inline quad3 portal_quad(ecs* world, entity e) {
    return (quad3) { zox_getv(e, Position3D), zox_getv(e, Rotation3D), float2_multiply_float(zox_getv(e, Size2), 0.5f) };
}

#include "view.c"
#include "surface.c"
#include "exit.c"
#include "crossing.c"
#include "args.c"
