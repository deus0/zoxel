#include "town.c"
#include "home.c"
#include "portal_house.c"
entity prefab_town;
entity prefab_home;
entity prefab_portal_house;

void zox_define_prefabs_towns(ecs* world) {
    if (prefab_tunk2) {
        zox_set(prefab_tunk2, TownMap, { 0 });
    }
    prefab_town = spawn_prefab_town(world);
    prefab_home = spawn_prefab_home(world);
    prefab_portal_house = spawn_prefab_portal_house(world);
}
