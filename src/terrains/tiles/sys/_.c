#include "collision.c"

static void zox_systems_tile_terrains(ecs* world) {
    // after physics2 moved the bodies (imported before)
    zox_system(
        tile_collision_system,
        zoxp_physics,
        [in] core.Size2,
        [out] physics2.LastPosition2,
        [out] transforms2.Position2,
        [out] physics2.Velocity2D,
        [out] physics.Grounded,
        [none] !colliders.NoClip
    );
}
