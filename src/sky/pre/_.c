entity prefab_sun;
#include "sun.c"

void zox_prefabs_sky(ecs* world) {
    prefab_sun = spawn_prefab_sun(world);
}
