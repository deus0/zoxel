// flat things lying on a surface (a portal on its wall, a sign's text on its board): drawn between these they're over it
//  at any distance. Their gap to it is less than a step of depth from some 20 metres off, and the two flickered
//  - only the depth they're tested and kept with is nearer, by a few of its steps: nothing's moved
#define layered_slope -1.0f     // of a pixel's own change in depth, seen from the side
#define layered_steps -4.0f     // of the depth buffer's steps

static inline void zox_gpu_layered_begin() {
    zox_gpu_enable_polyoffset();
    zox_gpu_polyoffset(layered_slope, layered_steps);
}

static inline void zox_gpu_layered_end() {
    zox_gpu_polyoffset(0, 0);
    zox_gpu_disable_polyoffset();
}
