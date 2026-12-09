// Game platform integrations on top of Apps.
#include "steam/_.c"

void import_platforms(ecs* world) {
    zox_module(platforms);
    zox_add_module(steam);
}
