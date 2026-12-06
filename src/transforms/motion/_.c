extern double zox_delta_time;
extern entity zoxp_spawn;
extern entity zoxp_trails;
extern entity zoxp_billboards;

#include "com/_.c"
#include "sys/follow.c"
#include "sys/trail.c"
#include "sys/billboards.c"

void import_motion(ecs* world) {
    zox_module(motion);
    zox_components_motion(world);
    zox_system_1(
        follow_pose_system,
        zoxp_spawn,
        [none] (motion.FollowTargetLink, *)
    );
    zox_system(
        trail_system,
        zoxp_trails,
        [in] UITrail,
        [out] transforms3.Position3D
    );
}

// cameras and 3D elements are imported after transforms, so their existing module invokes this registration
void motion_billboards_register(ecs* world) {
    motion_render_disabled = ecs_lookup(world, "rendering.RenderDisabled");
    zox_filter(
        billboard_cameras,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [none] cameras.Camera3
    );
    zox_system_ctx(
        billboard_system,
        zoxp_billboards,
        billboard_cameras,
        [in] transforms3.Position3D,
        [out] transforms3.Rotation3D,
        [none] motion.ElementBillboard
    );
}
