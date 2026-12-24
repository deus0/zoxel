// todo: add AABB (then detailed voxel) to Sphere [overlap] events for pickups
#include "com/_.c"
#include "fun/_.c"
#include "chunks3/_.c"
#include "ins/_.c"
#include "sys/_.c"

void import_colliders3(ecs* world) {
    zox_module(colliders3);
    zox_components_colliders3(world);
    zox_systems_colliders3(world);
}
