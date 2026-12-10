/*
 *  Zox Platforms
 *
 *      - platform specific implementations here
 * */
 #if defined(__EMSCRIPTEN__)

    #ifndef zox_web
        #define zox_web
    #endif

    // custom defines for web
    #define zox_disable_module_networking
    // #define zox_disable_terrain_textures // this kinda breaks
    #define zox_disable_render_element3D
    // #define zox_disable_post_processing

#endif

#if defined(STEAMDECK)
    #define zoxel_on_steamdeck
#endif

#include "fun/_.c"
#include "dat/settings.c"
#include "dbg/_.c"
