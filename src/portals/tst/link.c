// portal_link: a pair leads both ways; linking one elsewhere, or destroying it, shuts the one it leaves
//  - one closed is no portal at once, its other shut, then shrinks and is gone; one opened in grows to its size, never past it
//  - its lifetime ends it, without one it stays; gone with its terrain
entity zox_tst_portal_ends[5], zox_tst_portal_closing[2];
float zox_tst_portal_shrunk = 1, zox_tst_portal_grown = 0;
entity zox_tst_portal_terrain = 0;
int zox_tst_portal_frames = 0;

static entity zox_tst_portal_other(ecs* world, int i) {
    return zox_get_link(world, zox_tst_portal_ends[i], PortalLink);
}

byte zox_tst_portal_link_ready(ecs* world) {
    entity* p = zox_tst_portal_ends;
    if (zox_tst_portal_frames++ == 0) {
        zox_tst_portal_terrain = zox_new();
        for (int i = 0; i < 5; i++) {
            p[i] = spawn_portal(world, prefab_portal, i == 4 ? zox_tst_portal_terrain : 0, (float3) { i, 0, 0 },
                quaternion_identity, (float2) { 1, 2 }, color_white, i == 3 ? 0.05 : 0);
        }
        zox_tst_check(!zox_tst_portal_other(world, 0), "a new portal leads somewhere");
        zox_tst_check(fabsf(zox_getv(p[1], Position3D).z - portal_surface_offset) < 0.0001f, "a portal isn't off its surface");
        portals_link(world, p[0], p[1]);
        zox_tst_check(zox_tst_portal_other(world, 0) == p[1] && zox_tst_portal_other(world, 1) == p[0], "a pair doesn't lead both ways");
        portals_link(world, p[2], p[1]);
        zox_tst_check(!zox_tst_portal_other(world, 0), "the portal left still leads there");
        zox_tst_check(zox_tst_portal_other(world, 2) == p[1] && zox_tst_portal_other(world, 1) == p[2], "the new pair doesn't lead both ways");
        portals_link(world, p[2], p[1]);
        zox_tst_check(zox_tst_portal_other(world, 2) == p[1] && zox_tst_portal_other(world, 1) == p[2], "linked again, the pair came apart");
        zox_delete(p[1]);
        zox_tst_check(!zox_tst_portal_other(world, 2), "a destroyed portal's other still leads to it");
        portals_link(world, p[0], p[2]);
        portals_unlink(world, p[0]);
        zox_tst_check(!zox_tst_portal_other(world, 0) && !zox_tst_portal_other(world, 2), "an unlinked pair still leads somewhere");
        zox_delete(zox_tst_portal_terrain);
        entity* c = zox_tst_portal_closing;
        for (int i = 0; i < 2; i++) {
            c[i] = spawn_portal(world, prefab_portal, 0, (float3) { i, 9, 0 }, quaternion_identity, portal_door_size, color_white, 0);
        }
        portals_link(world, c[0], c[1]);
        portal_close(world, c[0]);
        zox_tst_check(zox_valid(c[0]) && !zox_has(c[0], Portal), "a closing portal is still one");
        zox_tst_check(!zox_get_link(world, c[1], PortalLink), "a closing portal's other still leads there");
        portal_open_in(world, c[1]);
        zox_tst_check(zox_getv(c[1], PortalOpened) == 0, "one opening is there at once");
        return 0;
    }
    zox_tst_waiting = "the portal with a lifetime to end";
    if (zox_valid(zox_tst_portal_closing[0])) {
        zox_tst_portal_shrunk = float_min(zox_tst_portal_shrunk, zox_getv(zox_tst_portal_closing[0], PortalOpened));
    }
    zox_tst_portal_grown = float_max(zox_tst_portal_grown, zox_getv(zox_tst_portal_closing[1], PortalOpened));
    return (!zox_valid(p[3]) && !zox_valid(zox_tst_portal_closing[0]) && zox_getv(zox_tst_portal_closing[1], PortalOpened) == 1) ||
        zox_tst_portal_frames > 600;
}

void zox_tst_portal_link_check(ecs* world) {
    zox_tst_check(!zox_valid(zox_tst_portal_closing[0]), "a closed portal never went");
    zox_tst_check(zox_tst_portal_shrunk < 0.9f, "a closed portal went without shrinking [%.2f]", zox_tst_portal_shrunk);
    zox_tst_check(zox_tst_portal_grown <= 1, "one opening grew to [%.2f] of its size", zox_tst_portal_grown);
    zox_tst_check(zox_getv(zox_tst_portal_closing[1], PortalOpened) == 1, "one opened isn't its whole size");
    zox_tst_check(!zox_valid(zox_tst_portal_ends[3]), "a portal outlived its lifetime");
    zox_tst_check(!zox_valid(zox_tst_portal_ends[4]), "a portal outlived its terrain");
    zox_tst_check(zox_valid(zox_tst_portal_ends[0]) && zox_valid(zox_tst_portal_ends[2]), "a portal without a lifetime ended");
}
