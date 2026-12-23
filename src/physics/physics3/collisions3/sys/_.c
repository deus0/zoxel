// #include "response.c"
#include "spheres_debug.c"
#include "friction.c"
#include "collision_debug.c"

void zox_systems_collisions3(ecs *world) {
    // todo: reset collision on detection - so we can use it anywhere in our cycle
    //      maybe we keep last_collision state? and we response based on it?? idk
    //      idk how the systems might overlap so its hard
    zox_system_1(
        collision_debug_system,
        zoxp_spawn,
        [in] colliders3.CollisionDistance,
        [in] transforms3.Position3D,
        [in] colliders3.Collision,
        [in] transforms3.Bounds3D,
    );
#ifdef zox_gizmos_sphere_colliders
    zox_system_1(
        sphere_collider_draw_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [in] colliders3.SphereRadius,
        [none] colliders3.SphereCollider,
        [none] !core.Invisible,
    );
#endif
}
