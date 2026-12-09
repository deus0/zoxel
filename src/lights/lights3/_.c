/*
 * Module: Lights3
 *
 *      - Used to lightup voxel worlds
 *
 * */
#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"

static void gpu_dispose_gpu_meshing_event(iter* it) {
    zox_sys_world();
    gpu_dispose_gpu_meshing(world);
}

static void gpu_restore_gpu_meshing_event(iter* it) {
    zox_sys_world();
    gpu_restore_gpu_meshing(world);
}

void import_lights3(ecs* world) {
    zox_on_add(gpu_dispose_gpu_meshing_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_gpu_meshing_event, [none] rendering.RenderingRestored);
    zox_module(lights3);
    zox_components_lights3(world);
    zox_systems_lights3(world);
    zox_systems_light_transitions(world);
    spawn_prefabs_lights3(world);
    // initialize_settings_lights3(world);
}

// ATM: Refactoring queues, so i can make sure not to spread light if darkbeam or darklight exists
// TODO: Player to place with VoxelNodeQueue
// TODO: Clear VoxelNodeQueue end of Frame
// TODO: use VoxelNodeQueue to add to light queues
//      - Remove Block = check if above is sunlight - Propogate sides
//      - Add Block - if above is sun, shadow down
// TODO: Oursunbeams and propogation batch, should be stopping at solids, and propogatingfrom that
// TODO: Propogate out from voxels with light emmision property
