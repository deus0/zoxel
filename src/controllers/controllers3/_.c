// TODO: Make player just alter a MovementInput float2, then in Character, it grabs that, this seperates the control scheme from the movement itself
const float player_pickup_radius = 0.6f; // 0.16f

#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "eve/_.c"
#include "sys/_.c"
#include "game/_.c"
#include "dbg/_.c"

void import_controllers3(ecs* world) {
    zox_module(controllers3);
    zox_components_controllers3D(world);
    zox_systems_controllers3(world);
    zox_systems_controllers3_game(world);
    spawn_prefabs_controllers3(world);
    spawn_actions_controllers3(world);
    zox_events_controllers(world);
}