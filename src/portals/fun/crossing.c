// the first open portal a way from one point to another goes in at: how far along (0 to 1), -1 for none
//  - for what goes through on its own, not as a body does (portal_traverse_system): a projectile
float portal_crossing(ecs* world, entity terrain, float3 from, float3 to, quad3* in, quad3* out) {
    float soonest = -1;
    zox_each_begin(Portal);
        const entity other = zox_get_link(world, e, PortalLink);
        if (!zox_valid(other) || zox_get_link(world, e, TerrainLink) != terrain) {
            continue;
        }
        const quad3 q = portal_quad(world, e);
        const float t = quad3_crossing(&q, from, to);
        if (t >= 0 && (soonest < 0 || t < soonest)) {
            soonest = t;
            *in = q;
            *out = portal_quad(world, other);
        }
    zox_each_end();
    return soonest;
}
