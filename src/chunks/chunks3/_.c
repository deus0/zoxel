/*
 * +------------------------------------------------------+
 * | Zox Module: Chunks3                                  |
 * |                                                      |
 * |  Generation - Octrees - Meshing - Spatial - Chunk    |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - core voxel code
 *      - octree node, goes down n levels
 *      - can be rendered as cubes and optimized triangles
 *
 * */
#include "set/_.c"
#include "com/_.c"
#include "dat/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "io/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif
#ifndef zox_disable_net
    #include "net/_.c"
#endif

static void gpu_dispose_vox_gpu_event(iter* it) {
    zox_sys_world();
    gpu_dispose_vox_gpu(world);
}

static void gpu_restore_vox_gpu_event(iter* it) {
    zox_sys_world();
    gpu_restore_vox_gpu(world);
}

void import_chunks3(ecs* world) {
    zox_on_add(gpu_dispose_vox_gpu_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_vox_gpu_event, [none] rendering.RenderingRestored);
    zox_module(chunks3);
    // the children on each side of a node, which faces hide reads (get_node_sides_all_hide: colored meshes, borders):
    //  filled once here (the sides system filled it each run, before SidesOctree went)
    init_side_child_indices();
    zox_components_chunks3(world);
    zox_systems_chunks3(world);
    zox_systems_chunksio(world);
    spawn_prefabs_chunks(world);
    chunks3_settings_events(world);
#ifdef zox_tests
    zox_tests_chunks3(world);
    zox_tsts_chunks3_positions();
    zox_tsts_chunks3_mesh_unique();
    zox_tsts_chunks3_io();
    zox_tsts_chunks3_vox_mesh_grid();
    zox_tsts_chunks3_perf_meshing();
    zox_tsts_chunks3_vox_materials();
#ifndef zox_module_universe
    zox_tsts_icon_bake(world);  // a realm's items' models (models, above chunks): moves there with a one-model fixture
#endif
    zox_tsts_chunks3_gpu_mesh();
    zox_tsts_chunks3_gpu_vox_colors();
    zox_tsts_chunks3_debug_octree();
#endif
#ifndef zox_disable_net
    zox_add_module(chunks3net);
#endif
}

