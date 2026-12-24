#include "traverse.c"

void zox_systems_portals(ecs* world) {
    zox_filter(
        portals,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] core.Size2,
        [none] portals.Portal
    );
    // after terrain_collision_system: where the frame's move really left it
    zox_system_ctx(
        portal_traverse_system,
        zoxp_physics,
        portals,
        [in] transforms3.Bounds3D,
        [out] transforms3.Position3D,
        [out] transforms3.Rotation3D,
        [out] physics3.Velocity3D,
        [in] ?portals.PortalPoint,
        [none] !colliders.NoClip,
        [none] !portals.Portal
    );
    zox_on_add(portal_traversed_event, [none] portals.PortalTraversed);
}
