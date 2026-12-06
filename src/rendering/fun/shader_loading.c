zox_hook(load_shader, (ecs* world), (world))

void process_shaders(ecs *world) {
    if (!rendering_initialized) {
        zox_loge("Rendering is not enabled.");
        //exit(1);
    } else {
        render_view_create();
        run_hook_load_shader(world);
    }
}
