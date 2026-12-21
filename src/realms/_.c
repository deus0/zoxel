
// todo: we really should fadeoout first before generating realm!
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "sys/_.c"

void import_realms(ecs* world) {
    zox_module(realms);
    zox_components_realms(world);
    zox_systems_realms(world);
    spawn_prefabs_realms(world);
}
