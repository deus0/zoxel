#include "joysticks.c"

void zox_systems_touch(ecs *world) {
    // after the current finger's UI raycast, so a UI press never spawns a joystick over it
    zox_system(
        virtual_joystick_system,
        zoxp_post_update,
        [in] core.Target,
        [in] inputs.ZevicePointerPosition,
        [in] inputs.ZevicePointer,
        [none] inputs.Zevice
    );
}
