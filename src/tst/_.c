// the game's speed runs and picture tools: it has no tests, an engine rule is tested in the engine
#include "actions/_.c"
#include "xr/_.c"

void zox_tsts_zoxel(ecs* world) {
    zox_tsts_zoxel_actions(world);
    zox_tsts_zoxel_xr(world);
}
