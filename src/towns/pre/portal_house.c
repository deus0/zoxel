// a building like a home's, its own size and height, not one anybody lives in
entity spawn_prefab_portal_house(ecs* world) {
    const entity e = spawn_prefab_home(world);
    zox_remove(e, Home);
    zox_add(e, PortalHouse);
    zox_setv(e, HomeHeight, portal_house_height);
    zox_setv(e, PortalRegion, int2_zero);
    return e;
}
