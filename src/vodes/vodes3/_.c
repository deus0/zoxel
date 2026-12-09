// Vodes3 are our Voxel Entities in the World!

byte block_vox_render_at_lod = 0;
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_vodes3(ecs* world) {
    zox_module(vodes3);
    zox_components_vodes3(world);
    zox_systems_vodes3(world);
    add_hook_spawn_prefabs(zox_prefabs_vodes3);
    add_hook_spawn_prefabs(zox_events_vodes3);
#ifdef zox_tests
    zox_tsts_vodes3(world);
    zox_tsts_block_breaks(world);
    zox_tsts_vode_overlap(world);
    zox_tsts_vox_instances_stress();
#endif
}
