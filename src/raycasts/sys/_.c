#include "camera_rays.c"

void zox_systems_raycasts(ecs* world) {
    zox_system(
        camera_ray_system,
        zoxp_update,
        [out] raycasts.RaycastOrigin,
        [out] raycasts.RaycastNormal,
        [none] !raycasts.RaycastHanded
    );
}
