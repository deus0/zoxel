
// should live for .1 seconds
const float line_frame_timing = 1 / 10.0f;
#include "com/_.c"
#include "sta/_.c"
#include "pre/_.c"
#include "shd/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void gpu_dispose_lines3_event(iter* it) {
    zox_sys_world();
    gpu_dispose_lines3(world);
}

static void gpu_restore_lines3_event(iter* it) {
    zox_sys_world();
    gpu_restore_lines3(world);
}

void import_lines3(ecs* world) {
    zox_on_add(gpu_dispose_lines3_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_lines3_event, [none] rendering.RenderingRestored);
    zox_module(lines3);
    zox_components_lines3(world);
    zoxd(MaterialLine3D);
    zoxd(MaterialLine3DInstanced);
    zox_systems_lines3(world);
    spawn_prefabs_lines3D(world);
    zox_on_add(material_line3D_ready_event, [none] rendering.MaterialReady, [none] lines3.MaterialLine3D);
    zox_on_add(material_line3D_instanced_ready_event, [none] rendering.MaterialReady, [none] lines3.MaterialLine3DInstanced);
    zox_shaders_lines3(world);
#ifdef zox_tests
    zox_tsts_lines3(world);
#endif
}
