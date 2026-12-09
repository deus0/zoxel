void process_shaders(ecs* world) {
    if (!rendering_initialized) {
        zox_loge("Rendering is not enabled.");
        return;
    }
    render_view_create();
    spawn_shaders_basics2D(world);
    spawn_materials_elements(world);
    spawn_materials_render_textures(world);
    spawn_shaders_basics3D(world);
    spawn_shader_line2D(world);
    spawn_shaders_lines3D(world);
    zox_shaders_weather(world);
    spawn_shaders_particles3D(world);
    zox_shaders_sky(world);
}
