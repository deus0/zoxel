// a smooth terrain as colliders3 reads it, its heights where they are; 0 if they don't fit its cells
byte poly_ground(ecs* world, entity terrain, collider_heights3* ground) {
    if (!zox_valid(terrain) || !zox_has(terrain, PolyTerrain)) {
        return 0;
    }
    const PolyHeights* heights = zox_get(terrain, PolyHeights);
    const PolyCells* cells = zox_get(terrain, PolyCells);
    const Size2* size = zox_get(terrain, Size2);
    if (!heights || !cells || !size || cells->value.x <= 0 || cells->value.y <= 0 || size->value.x <= 0 || size->value.y <= 0 ||
        !heights->value || (size_t) heights->length != ((size_t) cells->value.x + 1) * ((size_t) cells->value.y + 1)) {
        return 0;
    }
    *ground = (collider_heights3) { heights->value, cells->value, size->value };
    return 1;
}

#include "feet.c"
