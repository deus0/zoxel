#include "population.c"
#include "ghost.c"
#include "kept.c"

static inline byte can_have_characters(ecs* world, entity chunk) {
    return zox_getv(chunk, NpcSpawnZone);
}
