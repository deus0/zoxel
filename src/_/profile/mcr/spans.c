// Each system's span a frame, for the profiler (report.c; --profile in release builds too, where nothing records them
//  and it falls back to flecs' times): recorded by zox_sys_on_begin in test builds, closed when the system's function
//  returns, wherever it returns (a return before zox_sys_on_end left it open: the profiler fell back to flecs' time)
//  - begin to end: its first thread's start to its last thread's end, a multi threaded system's real time in the
//    frame (flecs' time_spent is its cpu time summed; divided by the workers, a frame held by one thread's big item
//    looked like nothing)
//  - workers run a phase's multi threaded systems back to back, no barrier between: spans overlap, the frame's busy
//    time is their union; a system's slice (its longest run on one thread) says which one holds the others up
//  - total, runs, rows: its cpu time over every thread, its calls, the entities they were given (it->count)
//  - draws, indices: the gpu draws it recorded and their indices (zox_gpu_drew, counted between its start and end: a
//    render system's; another drawing on a worker at the same time counts in both)
//  microseconds, a monotonic clock
typedef struct {
    ulong begin;    // the earliest start this frame, (ulong) -1 none
    ulong end;      // the latest end this frame
    ulong slice;    // its longest run on one thread this frame (its biggest piece of work)
    ulong total;    // its runs summed (cpu time, every thread)
    uint runs;
    uint rows;
    ulong draws;
    ulong indices;
} zox_system_span;
extern zox_system_span zox_system_spans[zox_max_systems];
extern ulong zox_gpu_draws, zox_gpu_draw_indices;

static inline ulong zox_span_now() {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (ulong) now.tv_sec * 1000000 + (ulong) now.tv_nsec / 1000;
}

// a system's index in zox_systems, -1 if it isn't one
static inline int zox_system_index(entity system) {
    for (int i = 0; i < zox_systems_count; i++) {
        if (zox_systems[i] == system) {
            return i;
        }
    }
    return -1;
}

static inline void zox_system_span_add(int index, ulong begin, ulong end, uint rows, ulong draws, ulong indices) {
    zox_system_span* span = &zox_system_spans[index];
    ulong old = __atomic_load_n(&span->begin, __ATOMIC_RELAXED);
    while (begin < old && !__atomic_compare_exchange_n(&span->begin, &old, begin, 1, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) { }
    old = __atomic_load_n(&span->end, __ATOMIC_RELAXED);
    while (end > old && !__atomic_compare_exchange_n(&span->end, &old, end, 1, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) { }
    const ulong slice = end - begin;
    old = __atomic_load_n(&span->slice, __ATOMIC_RELAXED);
    while (slice > old && !__atomic_compare_exchange_n(&span->slice, &old, slice, 1, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) { }
    __atomic_fetch_add(&span->total, slice, __ATOMIC_RELAXED);
    __atomic_fetch_add(&span->runs, 1, __ATOMIC_RELAXED);
    __atomic_fetch_add(&span->rows, rows, __ATOMIC_RELAXED);
    __atomic_fetch_add(&span->draws, draws, __ATOMIC_RELAXED);
    __atomic_fetch_add(&span->indices, indices, __ATOMIC_RELAXED);
}

#ifdef zox_time_systems

#define zox_sys_on_begin()\
    uint process_count = 0; \
    double system_time_begin = get_time_ms(); \
    byte is_count_process = ecs_has(\
        it->world,\
        it->system,\
        SystemProcessed)\

#define zox_sys_on_end()\
    double system_delta_time = get_time_ms() - system_time_begin;\
    if (ecs_has(it->world, it->system, SystemDelta)) { \
        double current_delta = ecs_get(it->world, it->system, SystemDelta)->value; \
        if (system_delta_time > current_delta) { \
            SystemDelta* system_delta = ecs_get_mut(\
                it->world, it->system, SystemDelta); \
            system_delta->value = system_delta_time; \
        } \
    } \
    \
    if (is_count_process && process_count) { \
        int current = ecs_get(it->world, it->system, SystemProcessed)->value;\
        if (process_count > current) {\
            SystemProcessed* system_processed = ecs_get_mut(\
                it->world, it->system, SystemProcessed); \
            system_processed->value = process_count; \
            /* ecs_set(it->world, it->system, SystemProcessed, { process_count }); */ \
        }\
    }

#elif defined(zox_tests)

typedef struct {
    int index;
    uint rows;
    ulong begin;
    ulong draws;
    ulong indices;
} zox_span_guard;

static inline void zox_span_guard_close(const zox_span_guard* guard) {
    if (guard->index >= 0) {
        // the frame's counts are taken (exchanged to 0) only between frames, never while systems run
        zox_system_span_add(guard->index, guard->begin, zox_span_now(), guard->rows,
            __atomic_load_n(&zox_gpu_draws, __ATOMIC_RELAXED) - guard->draws,
            __atomic_load_n(&zox_gpu_draw_indices, __ATOMIC_RELAXED) - guard->indices);
    }
}

// a function run by more than one system: looked up again when its system changes (a static index alone gave the
//  first system's span every system's time)
static inline int zox_span_index_of(entity system, entity* cached_system, int* cached_index) {
    if (*cached_system != system) {
        *cached_index = zox_system_index(system);
        *cached_system = system;
    }
    return *cached_index;
}

#define zox_sys_on_begin(T)\
    uint process_count = 0;\
    static __thread entity zox_span_system = 0;\
    static __thread int zox_span_index = -1;\
    __attribute__((cleanup(zox_span_guard_close))) const zox_span_guard zox_span = {\
        zox_span_index_of(it->system, &zox_span_system, &zox_span_index), (uint) it->count, zox_span_now(),\
        __atomic_load_n(&zox_gpu_draws, __ATOMIC_RELAXED), __atomic_load_n(&zox_gpu_draw_indices, __ATOMIC_RELAXED) }

#define zox_sys_on_end(T)\
    (void) process_count

#else

#define zox_sys_on_begin(T)\
    uint process_count = 0;

#define zox_sys_on_end(T)\
    (void) process_count

#endif

zox_system_span zox_system_spans[zox_max_systems];
