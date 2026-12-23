#include "spheres.c"

void zox_systems_colliders3(ecs* world) {
    // TODO: split up between response and detect
    zox_filter(
        sphere_colliders,
        [in] transforms3.Position3D,
        [in] SphereRadius,
        [in] colliders.CollisionDisabled,
        [none] SphereCollider
    );
    zox_system_ctx_1(
        sphere_collide_system,
        zoxp_spawn,
        sphere_colliders,
        [in] transforms3.Position3D,
        [in] SphereRadius,
        [in] colliders.CollisionDisabled,
        [none] SphereCollider
    );
}
