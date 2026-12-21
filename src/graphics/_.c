/*
 *  Zoxel Graphics
 *
 *      - Imports one of the sub modules based on compiler
 *
 * */
byte zox_render_lines = 0;
byte zox_disable_post_processing = 0;
#include "dat/gpu_counts.c"
#include "dat/gpu_cache.c"
#include "dat/render_backend.c"
#include "dat/opengl_mode.c"
#include "dat/shared_blocks.c"
#include "dat/hdr_output.c"
#include "dat/multiview.c"

typedef struct {
    guint buffer;
    size_t offset;
    size_t size;
    void* out;
} GpuStorageRead;

#ifdef zox_opengl
    #include "opengl/_.c"
#elif zox_vulkan
    #include "vulkan/_.c"
#else
    #include "headless/_.c"
#endif
#ifndef zox_vulkan
static inline byte zox_gpu_storage_read_many(const GpuStorageRead* reads, size_t count) {
    for (size_t i = 0; i < count; i++) {
        if (!zox_gpu_storage_read(reads[i].buffer, reads[i].offset, reads[i].size, reads[i].out)) {
            return 0;
        }
    }
    return 1;
}


// a render system, run now on this thread (vulkan can split parallel ones across threads, fun/workers.c)
static inline void zox_gpu_run_system(ecs* world, entity system, byte parallel) {
    (void) parallel;
    zox_run(world, system);
}
#endif
#include "fun/shared_blocks.c"
#include "fun/png.c"
#include "fun/bmp.c"
#include "fun/screenshot.c"
#include "fun/gif.c"
#include "fun/frames.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_graphics(ecs* world) {
    zox_module(graphics);
#ifdef zox_opengl
    zox_add_module(opengl);
#elif zox_vulkan
    zox_add_module(vulkan);
#else
    zox_add_module(headless);
#endif
#ifdef zox_tests
    zox_tsts_graphics();
#endif
}
