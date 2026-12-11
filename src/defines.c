// #### INCLUDES ####
#define _POSIX_C_SOURCE 200809L
// Platforms
#if defined(__EMSCRIPTEN__)
    #ifndef zox_web
        #define zox_web     // the web build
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
#ifdef zox_windows
    #define max_args 64
    #define max_arg_len 256
    #define WIN32_LEAN_AND_MEAN
#endif
// OpenGL
#define GL_GLEXT_PROTOTYPES
// Game
#ifndef zox_module_universe
    #ifndef zox_game
        #define zox_game zoxel
    #endif
    #define str_macro(x) #x
    #define inc_nexus_game(x) str_macro(../gam/x/_.h)     // the game, a module on top: its generated header
    #define zox_nexus_game inc_nexus_game(zox_game)
#endif

#ifndef zox_names
    #if defined(zox_logs) || defined(flecs_profiler)
        #define zox_names
    #endif
#endif
#ifdef zox_debug
    #define zox_debug_settings
    // #define zox_disable_logs
#endif

// Temp
// #define zox_time_systems

// Flecs
#define FLECS_CUSTOM_BUILD
#define FLECS_MODULE
#define FLECS_SYSTEM
#define FLECS_PIPELINE
#define FLECS_PREFAB          // new in 4.2: EcsPrefab, IsA instancing
#define FLECS_STATS           // flecs.c always has it, this shows its api: pipeline sync points (tst pipeline_syncs)
// Idk what this does really, maybe faster?
// #define FLECS_CACHED_QUERIES  // likely needed: systems use cached queries
// #define FLECS_PROFILER
#ifdef flecs_profiler
    #define FLECS_STATS
    #define FLECS_REST
    #define FLECS_HTTP
    #define FLECS_METRICS
#endif
