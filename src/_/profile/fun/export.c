// the profiler's raw data, streamed to a folder while it runs (zox_profile_export_begin to _end: control's
//  profile <name> / profile end): every frame, every system in it, as csv; bsh/tools/profile_summary.sh sums it up
//  (fps, lows, the gpu's time, systems by average, the slowest frames whole). Nothing is summed here
//  - frames.csv: frame, wall_ms (the whole frame), systems_ms (their spans' union), merges_ms, observers_ms,
//      gpu_ms (the gpu's time on a frame, timestamps: read two or three frames late), commands, adds, removes, sets,
//      deletes, tables (made), cpu_ms (the process's cpu time that frame, every thread: over wall_ms, cores busy at
//      once), memory_mb (resident), entities, draws, indices (submitted: zox_gpu_drew), gpu_wait_ms (the cpu's waits on
//      the gpu that frame: fences, idles, readbacks; zox_gpu_waited), wait_where (its longest's)
//  - systems.csv: frame, system (systems.csv's id), begin_us, end_us (its first start and last end, the clock's
//      microseconds: 0 without a span), ms (its longest thread's, or flecs' own time without a span), cpu_ms (every
//      thread's), runs, rows (entities given), draws, indices (the gpu draws it recorded, their indices)
//  - observers.csv: frame, observer (its name), ms, calls (an observer's time and calls that frame, 0.01ms or more)
//  - names.csv: id, name, multi_threaded (written at the end)
static FILE* zox_profile_export_frames = NULL;
static FILE* zox_profile_export_systems = NULL;
static FILE* zox_profile_export_observers = NULL;
static char zox_profile_export_folder[512];

// starts streaming into folder (made already)
byte zox_profile_export_begin(const char* folder) {
    char path[600];
    snprintf(zox_profile_export_folder, sizeof(zox_profile_export_folder), "%s", folder);
    snprintf(path, sizeof(path), "%s/frames.csv", folder);
    zox_profile_export_frames = fopen(path, "w");
    snprintf(path, sizeof(path), "%s/systems.csv", folder);
    zox_profile_export_systems = fopen(path, "w");
    snprintf(path, sizeof(path), "%s/observers.csv", folder);
    zox_profile_export_observers = fopen(path, "w");
    if (!zox_profile_export_frames || !zox_profile_export_systems || !zox_profile_export_observers) {
        zox_loge("[profile] can't write to [%s]", folder);
        return 0;
    }
    fprintf(zox_profile_export_frames, "frame,wall_ms,systems_ms,merges_ms,observers_ms,gpu_ms,commands,adds,removes,sets,deletes,tables,cpu_ms,memory_mb,entities,draws,indices,gpu_wait_ms,wait_where,outside_ms,gap_ms,gap_after,flecs_ms,syncs,rematch_ms\n");
    fprintf(zox_profile_export_systems, "frame,system,begin_us,end_us,ms,cpu_ms,runs,rows,draws,indices\n");
    fprintf(zox_profile_export_observers, "frame,observer,ms,calls\n");
    return 1;
}

static inline void zox_profile_export_observer(int frame, const char* name, double ms, uint calls) {
    if (zox_profile_export_observers && ms >= 0.01) {
        fprintf(zox_profile_export_observers, "%i,%s,%.4f,%u\n", frame, name, ms, calls);
    }
}

static inline void zox_profile_export_system(int frame, int system, ulong begin, ulong end, double ms, double cpu_ms, double runs, double rows, ulong draws, ulong indices) {
    if (zox_profile_export_systems && ms > 0) {
        fprintf(zox_profile_export_systems, "%i,%i,%lu,%lu,%.4f,%.4f,%.0f,%.0f,%lu,%lu\n", frame, system, begin, end, ms, cpu_ms, runs, rows, draws, indices);
    }
}

// the process's cpu time in ms (every thread's), its resident memory in MB (linux and android: /proc)
static inline double zox_profile_cpu_ms() {
    struct timespec t;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1000000.0;
}

static inline double zox_profile_memory_mb() {
#ifdef zox_windows
    return 0;   // no /proc, no sysconf
#else
    static FILE* statm = NULL;
    if (!statm) {
        statm = fopen("/proc/self/statm", "r");
        if (!statm) {
            return 0;
        }
    }
    long pages = 0, resident = 0;
    rewind(statm);
    fflush(statm);
    if (fscanf(statm, "%ld %ld", &pages, &resident) != 2) {
        return 0;
    }
    return resident * (double) sysconf(_SC_PAGESIZE) / (1024.0 * 1024.0);
#endif
}

static inline void zox_profile_export_frame(ecs* world, int frame, double wall_ms, double systems_ms, double merges_ms,
    double observers_ms, long commands, long adds, long removes, long sets, long deletes, long tables, double wait_ms,
    const char* wait_where, double outside_ms, double gap_ms, const char* gap_after,
    double flecs_ms, long syncs, double rematch_ms) {
    static double cpu_last = 0;
    const double cpu = zox_profile_cpu_ms();
    const ulong draws = __atomic_exchange_n(&zox_gpu_draws, 0, __ATOMIC_RELAXED);
    const ulong indices = __atomic_exchange_n(&zox_gpu_draw_indices, 0, __ATOMIC_RELAXED);
    if (zox_profile_export_frames) {
        fprintf(zox_profile_export_frames, "%i,%.4f,%.4f,%.4f,%.4f,%.4f,%li,%li,%li,%li,%li,%li,%.4f,%.2f,%i,%lu,%lu,%.4f,%s,%.4f,%.4f,%s,%.4f,%li,%.4f\n", frame,
            wall_ms, systems_ms, merges_ms, observers_ms, zox_gpu_frame_ms, commands, adds, removes, sets, deletes, tables,
            cpu_last > 0 ? cpu - cpu_last : 0, zox_profile_memory_mb(), ecs_get_entities(world).alive_count, draws, indices,
            wait_ms, wait_where && wait_where[0] ? wait_where : "-", outside_ms, gap_ms,
            gap_after && gap_after[0] ? gap_after : "-", flecs_ms, syncs, rematch_ms);
    }
    cpu_last = cpu;
}
