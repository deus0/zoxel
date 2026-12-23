
#include "set/_.c"
zox_tag(JoystickUI);
zox_tag(SpawnVirtualJoystick);     // a finger that pressed, its joystick to spawn (virtual_joystick_spawn_system)
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"

void import_touch(ecs* world) {
    zox_module(touch);
    zoxd_tag(JoystickUI);
    zoxd_tag(SpawnVirtualJoystick);
    zox_systems_touch(world);
    spawn_prefabs_touch(world);
}