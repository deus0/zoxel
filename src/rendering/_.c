/*
 * +------------------------------------------------------------------+
 * | Zox Module: Rendering                                            |
 * |                                                                  |
 * |  Meshes - Materials - Shaders - GPU - Cameras                    |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#include "mcr/render_systems.c"
#define max_layers2D 256
byte zox_new_ui_renderer = 1;
#include "com/_.c"
#include "dat/_.c"
#include "set/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "sys/_.c"
#include "shd/_.c"
#include "fun/gpu_links.c"
#include "dbg/_.c"
#include "rendering2/_.c"
#include "rendering3/_.c"
#include "cameras/_.c"
#ifdef zox_tests
    #include "tst/_.c"
#endif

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

// void viewport_clear(ecs* world) {
void viewport_clear_system(iter* it) {
    zox_sys_on_begin();
    float4 clear = color_to_float4(viewport_clear_color);
    zox_gpu_set_clear_color(clear);
    zox_gpu_clear_viewport();
    zox_sys_on_end();
} zoxd_system(viewport_clear_system);

static void process_launch_rendering(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "rendering"), argv)) {
            process_arguments_rendering(world, argv, 3);
        }
    }
}

void import_rendering(ecs* world) {
    zox_module(rendering);
    zox_gpu_share_block("RenderView", zox_render_view_binding);
    initialize_render_loop();
    initialize_hook_load_shader();
    add_hook_gpu_dispose(gpu_dispose_rendering);
    add_hook_gpu_restore(gpu_restore_rendering);
    // ecs defines
    zox_components_rendering(world);
    zox_systems_rendering(world);
    // hooks
    add_hook_spawn_prefabs(spawn_prefabs_rendering);
    static const char* launch_args[] = { "-e", "--opengles", "--nopost", "--fog" };
    spawn_launch_args(world, zox_lookup(world, "rendering"), launch_args, 4);
    zox_on_add(process_launch_rendering, [none] args.ArgInvoke);
    zox_module_dispose(on_module_dispose_rendering);
    // prefab spawning
    zox_add_module(shaders);
    zox_add_module(rendering2);
    zox_add_module(rendering3);
    zox_add_module(render_cameras);
    // add_to_update_loop(viewport_clear);
    zox_system_1(
        viewport_clear_system,
        zoxp_begin,
        0
    );
#ifdef zox_tests
    zox_tsts_rendering(world);
#endif
}

