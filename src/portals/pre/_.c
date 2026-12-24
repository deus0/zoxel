#include "portal.c"

entity prefab_portal;

void spawn_prefabs_portals(ecs* world) {
    prefab_portal = spawn_prefab_portal(world);
}
