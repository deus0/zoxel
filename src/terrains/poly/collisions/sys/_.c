#include "capsule.c"
#include "box.c"
#include "probe.c"

static void zox_systems_poly_collisions(ecs* world) {
    zox_system(
        poly_capsule_collision_system,
        zoxp_physics,
        [out] transforms3.Position3D,
        [out] physics3.Velocity3D,
        [out] physics.Grounded,
        [none] !colliders.NoClip
    );
    zox_system(
        poly_box_collision_system,
        zoxp_physics,
        [in] transforms3.Bounds3D,
        [in] transforms3.Rotation3D,
        [out] transforms3.Position3D,
        [out] physics3.Velocity3D,
        [out] physics3.Omega3D,
        [out] physics.Grounded,
        [out] loose3.GroundNormal,
        [none] loose3.Loose3D,
        [none] !colliders.NoClip
    );
    zox_system(
        poly_surface_probe_system,
        zoxp_follow,
        [out] handling.SurfaceProbe
    );
}
