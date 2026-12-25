// portal_link: a pair leads both ways; linking one elsewhere, or destroying it, shuts the one it leaves
//  - one closed is no portal at once, its other shut, then shrinks and is gone; one opened in grows to its size, never past it
//  - its lifetime ends it, without one it stays; gone with its terrain
//  - all in one frame: the systems that move them on are run at set times

static entity zox_tst_portal_other(ecs* world, entity e) {
    return zox_get_link(world, e, PortalLink);
}

static void zox_tst_portal_pairs(ecs* world) {
    const entity terrain = zox_new();
    entity p[4];
    for (int i = 0; i < 4; i++) {
        p[i] = spawn_portal(world, prefab_portal, i == 3 ? terrain : 0, (float3) { i, 0, 0 }, quaternion_identity, (float2) { 1, 2 }, color_white, 0);
    }
    zox_tst_check(!zox_tst_portal_other(world, p[0]), "a new portal leads somewhere");
    zox_tst_check(fabsf(zox_getv(p[1], Position3D).z - portal_surface_offset) < 0.0001f, "a portal isn't off its surface");
    portals_link(world, p[0], p[1]);
    zox_tst_check(zox_tst_portal_other(world, p[0]) == p[1] && zox_tst_portal_other(world, p[1]) == p[0], "a pair doesn't lead both ways");
    portals_link(world, p[2], p[1]);
    zox_tst_check(!zox_tst_portal_other(world, p[0]), "the portal left still leads there");
    zox_tst_check(zox_tst_portal_other(world, p[2]) == p[1] && zox_tst_portal_other(world, p[1]) == p[2], "the new pair doesn't lead both ways");
    portals_link(world, p[2], p[1]);
    zox_tst_check(zox_tst_portal_other(world, p[2]) == p[1] && zox_tst_portal_other(world, p[1]) == p[2], "linked again, the pair came apart");
    zox_delete(p[1]);
    zox_tst_check(!zox_tst_portal_other(world, p[2]), "a destroyed portal's other still leads to it");
    portals_link(world, p[0], p[2]);
    portals_unlink(world, p[0]);
    zox_tst_check(!zox_tst_portal_other(world, p[0]) && !zox_tst_portal_other(world, p[2]), "an unlinked pair still leads somewhere");
    zox_delete(terrain);
    zox_tst_check(!zox_valid(p[3]), "a portal outlived its terrain");
    zox_delete(p[0]);
    zox_delete(p[2]);
}

static void zox_tst_portal_lifetimes(ecs* world) {
    const entity brief = spawn_portal(world, prefab_portal, 0, float3_zero, quaternion_identity, portal_door_size, color_white, 0.05);
    const entity stays = spawn_portal(world, prefab_portal, 0, float3_zero, quaternion_identity, portal_door_size, color_white, 0);
    const double delta = zox_delta_time;
    zox_delta_time = 0.03;
    zox_run(world, zox_id(destroy_in_time_system));
    zox_tst_check(zox_valid(brief), "a portal went before its lifetime was over");
    zox_run(world, zox_id(destroy_in_time_system));
    zox_delta_time = delta;
    zox_tst_check(!zox_valid(brief), "a portal outlived its lifetime");
    zox_tst_check(zox_valid(stays), "a portal without a lifetime ended");
    zox_delete(stays);
}

static void zox_tst_portal_opening(ecs* world) {
    entity c[2];
    for (int i = 0; i < 2; i++) {
        c[i] = spawn_portal(world, prefab_portal, 0, (float3) { i, 9, 0 }, quaternion_identity, portal_door_size, color_white, 0);
    }
    portals_link(world, c[0], c[1]);
    portal_close(world, c[0]);
    portal_open_in(world, c[1]);
    const double start = zox_current_time;     // their tweens'
    zox_tst_check(zox_valid(c[0]) && !zox_has(c[0], Portal), "a closing portal is still one");
    zox_tst_check(!zox_tst_portal_other(world, c[1]), "a closing portal's other still leads there");
    zox_tst_check(zox_getv(c[1], PortalOpened) == 0, "one opening is there at once");
    zox_tst_animation_run_at(world, zox_id(lerp_float_system), start + portal_close_time * 0.5);
    const float shrunk = zox_valid(c[0]) ? zox_getv(c[0], PortalOpened) : 0, grown = zox_getv(c[1], PortalOpened);
    zox_tst_check(shrunk > 0 && shrunk < 0.9f, "half way shut it's [%.2f] of its size", shrunk);
    zox_tst_check(grown > 0 && grown < 1, "on its way open it's [%.2f] of its size", grown);
    zox_tst_animation_run_at(world, zox_id(lerp_float_system), start + portal_open_time * 2);
    zox_tst_check(!zox_valid(c[0]), "a closed portal never went");
    zox_tst_check(zox_getv(c[1], PortalOpened) == 1, "one opened is [%.2f] of its size", zox_getv(c[1], PortalOpened));
    zox_delete(c[1]);
}

byte zox_tst_portal_link_ready(ecs* world) {
    zox_tst_portal_pairs(world);
    zox_tst_portal_lifetimes(world);
    zox_tst_portal_opening(world);
    return 1;
}
