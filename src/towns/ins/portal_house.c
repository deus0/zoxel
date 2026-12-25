// a town's portal house, its portal in it: shut until the one it leads to is there (sys/portals.c)
//  - its portal goes with it, and with the wall it's on
entity spawn_portal_house(ecs* world, entity prefab, entity town, entity terrain, lint seed, int2 position, byte floor, byte facing, int2 to) {
    const entity e = spawn_home(world, prefab, town, seed, position, byte2_single(portal_house_size), floor, facing);
    zox_setv(e, HomeHeight, portal_house_height);
    zox_setv(e, PortalRegion, to);
    const entity portal = spawn_portal(world, prefab_portal, 0, portal_house_point(position, floor, facing, zox_getv(terrain, BlockScale)),
        portal_house_rotation(facing), portal_door_size, portal_house_color, 0);
    zox_set_parent(world, portal, e);
    zox_link(world, portal, TerrainLink, terrain);
    zox_setv(portal, PortalAttached, 0);
    return e;
}
