// an npc walking a route: waypoints, each linked to the next (RouteNext), the last to the first for a loop. It follows
//  one (follow_target), and once near it (twice where it would stop: it slows into the turn, never stands) the next
void route_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(MoveToBuffer);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(MoveToBuffer, buffer);
        const entity waypoint = zox_get_link(world, e, FollowTarget);
        const entity next = zox_valid(waypoint) ? zox_get_link(world, waypoint, RouteNext) : 0;
        if (!zox_valid(next)) {
            continue;
        }
        float3 to = float3_sub(zox_getv(waypoint, Position3D), position->value);
        to.y = 0;
        if (float3_length(to) < buffer->value * 2) {
            zox_set_link(world, e, FollowTarget, next);
        }
    }
    zox_sys_on_end();
} zoxd_system(route_system);
