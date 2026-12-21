// the cpu's waits on the gpu (fences, idles, readbacks) summed, by where: the profiler shows a frame's, so a gpu stall
//  shows as one, not as whichever system happened to wait on it
double zox_gpu_wait_ms = 0;
double zox_gpu_wait_longest_ms = 0;
const char* zox_gpu_wait_longest = "";

// after a wait that began at begin (get_time_ms), where: a short name for it
static inline void zox_gpu_waited(const char* where, double begin) {
    const double ms = get_time_ms() - begin;
    zox_gpu_wait_ms += ms;
    if (ms > zox_gpu_wait_longest_ms) {
        zox_gpu_wait_longest_ms = ms;
        zox_gpu_wait_longest = where;
    }
}

// the gpu's time on its last timed frame (a backend's timestamps: vulkan's fun/timestamps.c), raw: the profiler's
//  export writes it each frame (frames.csv's gpu_ms)
double zox_gpu_frame_ms = 0;

static inline void zox_gpu_frame_timed(double ms) {
    zox_gpu_frame_ms = ms;
}

// the draws submitted (a backend's draw calls: vulkan's fun/draw.c, compute.c's indirect), their indices (an indirect
//  one's as the cpu knows them), raw: the profiler's export writes and clears them each frame. Atomic: workers record
ulong zox_gpu_draws = 0;
ulong zox_gpu_draw_indices = 0;

static inline void zox_gpu_drew(uint indices, uint instances) {
    __atomic_fetch_add(&zox_gpu_draws, 1, __ATOMIC_RELAXED);
    __atomic_fetch_add(&zox_gpu_draw_indices, (ulong) indices * instances, __ATOMIC_RELAXED);
}
