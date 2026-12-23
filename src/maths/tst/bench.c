// a perf test's timings: the same work run several times, its cost an item averaged over the runs, the slowest run beside it
//  - each run is timed as a whole (get_time_ms around a loop of a millisecond or more), never an item
//  - logged as one line a number (zox_tst_perf): "<what> [average] ns a <item>, slowest [run]"
typedef struct {
    int runs;
    double total;       // ns an item, a run's each
    double slowest;
} zox_tst_bench;

static inline void zox_tst_bench_add(zox_tst_bench* bench, const double ms, const double items) {
    const double ns = ms * 1000000.0 / items;
    bench->runs++;
    bench->total += ns;
    bench->slowest = ns > bench->slowest ? ns : bench->slowest;
}

static inline double zox_tst_bench_average(const zox_tst_bench* bench) {
    return bench->runs ? bench->total / bench->runs : 0;
}

static inline void zox_tst_bench_log(const zox_tst_bench* bench, const char* what, const char* item) {
    char unit[96];
    snprintf(unit, sizeof(unit), "ns a %s, slowest [%.3f]", item, bench->slowest);
    zox_tst_perf(what, zox_tst_bench_average(bench), unit);
}
