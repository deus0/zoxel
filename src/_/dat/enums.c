#define zox_render_backend_headless 0
#define zox_render_backend_opengl 1
#define zox_render_backend_vulkan 2
#define zox_render_backend_directx 3

#define zox_dirty_none 0
#define zox_dirty_trigger 1
#define zox_dirty_active 2
#define zox_dirty_end 3

#ifdef zox_core_implementation_visible
    #ifdef zox_opengl
        byte render_backend = zox_render_backend_opengl;
    #elif zox_headless
        byte render_backend = zox_render_backend_headless;
    #elif zox_vulkan
        byte render_backend = zox_render_backend_vulkan;
    #else
        byte render_backend = zox_render_backend_opengl;
    #endif
#else
    extern byte render_backend;
#endif
