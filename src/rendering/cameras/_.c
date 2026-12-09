
#include "com/_.c"
#include "post_processing/_.c"
#include "fun/render_camera.c"
#include "fun/gpu.c"
#include "pre/_.c"
#include "sys/_.c"

static void gpu_dispose_render_cameras_event(iter* it) {
    zox_sys_world();
    gpu_dispose_render_cameras(world);
}

static void gpu_restore_render_cameras_event(iter* it) {
    zox_sys_world();
    gpu_restore_render_cameras(world);
}

void import_render_cameras(ecs* world) {
    zox_on_add(gpu_dispose_render_cameras_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_render_cameras_event, [none] rendering.RenderingRestored);
    zox_module(render_cameras);
    zox_add_module(post_processing);
    zoxd_comopnents_render_cameras(world);
    zox_systems_rendering_cameras(world);
    spawn_prefabs_rendering_cameras(world);
}
