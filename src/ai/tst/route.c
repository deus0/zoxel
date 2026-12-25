// tst: npc_route, an npc on a route (RouteNext, sys/route.c) goes on to its waypoint's next near it, not before, and off
//  the last back to the first
//  - bare: three waypoints in a loop, an npc put at places round them, a frame each
//  - run: bash bsh/tst.sh npc_route
static entity zox_tst_route_points[3], zox_tst_route_npc;
static int zox_tst_route_frame;
static const struct { float x; byte follows; } zox_tst_route_steps[] = {
    { 5, 0 }, { 0.5f, 1 }, { 5, 1 }, { 9.5f, 2 }, { 19.5f, 0 },     // the last by the third: back to the first
};
#define zox_tst_route_steps_count (int) (sizeof(zox_tst_route_steps) / sizeof(*zox_tst_route_steps))

static byte zox_tst_route_ready(ecs* world) {
    if (!zox_tst_route_npc) {
        for (int i = 0; i < 3; i++) {
            zox_tst_route_points[i] = zox_new();
            zox_setv(zox_tst_route_points[i], Position3D, ((float3) { i * 10, 0, 0 }));
        }
        for (int i = 0; i < 3; i++) {
            zox_link(world, zox_tst_route_points[i], RouteNext, zox_tst_route_points[(i + 1) % 3]);
        }
        const entity e = zox_new();
        zox_add(e, Npc);
        zox_setv(e, MoveToBuffer, 0.5f);
        zox_link(world, e, FollowTarget, zox_tst_route_points[0]);
        zox_tst_route_npc = e;
    } else {
        const int i = zox_tst_route_frame++;
        const entity follows = zox_get_link(world, zox_tst_route_npc, FollowTarget);
        zox_tst_check(follows == zox_tst_route_points[zox_tst_route_steps[i].follows], "step [%i] at [%.1f] it follows [%s], expected [%i]",
            i, zox_tst_route_steps[i].x, zox_getn(follows), zox_tst_route_steps[i].follows);
    }
    if (zox_tst_route_frame < zox_tst_route_steps_count) {
        zox_setv(zox_tst_route_npc, Position3D, ((float3) { zox_tst_route_steps[zox_tst_route_frame].x, 1, 0 }));   // off the ground: level only
        return 0;
    }
    return 1;
}

static void zox_tst_route_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_route_frame == zox_tst_route_steps_count, "[%i] steps", zox_tst_route_frame);
}
