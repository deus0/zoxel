// the renderer, once the app has its gpu context (main.c, the renderer test fixture)
byte initialize_rendering(byte render_backend) {
    if (test_graphics() == EXIT_FAILURE) {
        return EXIT_FAILURE;
    }
    if (render_backend == zox_render_backend_headless) {
        return EXIT_SUCCESS;
    } else if (render_backend == zox_render_backend_opengl) {
        rendering_initialized = 1;
        return EXIT_SUCCESS;
    }
    else if (render_backend == zox_render_backend_vulkan) {
        rendering_initialized = 1;
        return EXIT_SUCCESS;
    }
    else {
        zox_loge("! unknown render_backend")
        return EXIT_FAILURE;
    }
}
