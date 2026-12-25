#include "loose.c"

void zox_systems_loose3(ecs* world) {
    // before the bodies' own steps: it reads the frame's forces and adds what they do to each other
    zox_filter(
        loose_and_standing,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] transforms3.Bounds3D,
        [in] physics3.Velocity3D,
        [out] physics3.Acceleration3D,
        [none] Loose3D || physics3.Balanced,
        [none] !colliders.NoClip
    );
    // (on no entities of its own: once a frame, all of them together)
    zox_system_ctx_1(
        loose3_system,
        zoxp_physics,
        loose_and_standing
    );
    // after its terrain said what it stands on
    zox_system(
        on_loose3_system,
        zoxp_follow,
        [in] OnLoose3D,
        [out] physics.Grounded
    );
}
