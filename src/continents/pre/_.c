#include "continent.c"
#include "plate.c"

void zox_prefabs_continents(ecs* world) {
    prefab_continent = spawn_prefab_continent(world);
    prefab_plate = spawn_prefab_plate(world);
}
