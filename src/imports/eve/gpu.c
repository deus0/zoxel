void gpu_dispose_imports(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        gpu_dispose_rendering(world);
        gpu_dispose_rendering2(world);
        gpu_dispose_rendering3(world);
        gpu_dispose_hdr_output(world);
        gpu_dispose_render_cameras(world);
        gpu_dispose_lines3(world);
        gpu_dispose_vox_gpu(world);
        gpu_dispose_gpu_meshing(world);
        gpu_dispose_particles3(world);
    }
}

void gpu_restore_imports(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        gpu_restore_rendering(world);
        gpu_restore_rendering2(world);
        gpu_restore_rendering3(world);
        gpu_restore_hdr_output(world);
        gpu_restore_render_cameras(world);
        gpu_restore_textures(world);
        gpu_restore_lines2(world);
        gpu_restore_lines3(world);
        gpu_restore_vox_gpu(world);
        gpu_restore_gpu_meshing(world);
        gpu_restore_weathers(world);
        gpu_restore_particles3(world);
    }
}
