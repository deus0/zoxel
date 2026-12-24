#include "cast.c"
#include "ball.c"
#include "land.c"

void zox_systems_portal_skills(ecs* world) {
    // main thread: both spawn
    zox_system_1(
        portal_cast_system,
        zoxp_spawn,
        [in] timers.Activate,
        [out] portal_skills.PortalSlot,
        [none] portal_skills.PortalCast
    );
    zox_system_1(
        portal_ball_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [in] physics3.Velocity3D,
        [in] portal_skills.PortalSlot,
        [none] portal_skills.PortalBall
    );
    zox_system(
        portal_land_system,
        zoxp_update,
        [in] portal_skills.PortalSlot,
        [none] portals.Portal
    );
}
