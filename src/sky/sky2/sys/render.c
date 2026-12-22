void skybox2_render_system(iter* it) {
    zox_sys_on_begin();
    if (noskybox || !global_mesh2.x || !global_mesh2.y) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MaterialGPULink);
    camera_filtering_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(MaterialGPULink, program);
        camera_filtering_check();
        if (!program->value) {
            continue;
        }
        zox_gpu_material(program->value);
        zox_gpu_bind_buffer_element(global_mesh2.x);
        zox_gpu_bind_buffer_array(global_mesh2.y);
        zox_gpu_enable_attribute_float2(0);
        zox_gpu_render(6);
        zox_gpu_disable_attribute(0);
        zox_gpu_reset_mesh();
        zox_disable_material();
    }
    zox_sys_on_end();
} zoxd_system(skybox2_render_system);
