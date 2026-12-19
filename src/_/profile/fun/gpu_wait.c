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
