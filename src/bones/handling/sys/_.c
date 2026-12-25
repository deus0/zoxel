#include "handling.c"
#include "hands.c"

void zox_systems_handling(ecs* world) {
    // before the walk poses the body, after its balance: what its hands pull at, how it leans and bends for it
    zox_system(
        handling_system,
        zoxp_update,
        [in] rendering3.BoneLinks,
        [out] Handling,
        [out] bones.LandDip,
        [none] bones.Skeleton,
        [none] physics.SimulationNear
    );
    // after physics moved it all and the swings had the arms: the hands on what they touch, where it is now
    zox_system(
        handling_hands_system,
        zoxp_follow,
        [in] rendering3.BoneLinks,
        [out] Handling,
        [none] bones.Skeleton,
        [none] physics.SimulationNear
    );
}
