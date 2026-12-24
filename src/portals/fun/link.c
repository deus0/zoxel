// two portals lead to each other: whichever they led to before are shut
//  - a destroyed one's link goes with it (flecs), its other is shut
void portals_link(ecs* world, entity a, entity b) {
    const entity ends[2] = { a, b };
    for (byte i = 0; i < 2; i++) {
        const entity old = zox_get_link(world, ends[i], PortalLink);
        if (zox_valid(old) && old != ends[!i]) {
            zox_set_link(world, old, PortalLink, 0);
        }
    }
    zox_set_link(world, a, PortalLink, b);
    zox_set_link(world, b, PortalLink, a);
}

void portals_unlink(ecs* world, entity e) {
    const entity other = zox_get_link(world, e, PortalLink);
    if (zox_valid(other)) {
        zox_set_link(world, other, PortalLink, 0);
    }
    zox_set_link(world, e, PortalLink, 0);
}
