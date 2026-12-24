#include "portal.c"
#include "view.c"

entity prefab_portal;
entity prefab_portal_view;

void zox_prefabs_portals(ecs* world) {
    prefab_portal = spawn_prefab_portal(world);
    prefab_portal_view = spawn_prefab_portal_view(world);
    zox_link(world, prefab_portal, MaterialLink, spawn_material_portal(world));
}
