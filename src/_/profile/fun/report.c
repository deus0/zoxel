// A frame profiler for tests: finds what makes a frame slow (lag spikes)
//  - zox_tst_profile_frame once a frame: the frame's time, and every system's time that frame
//  - a system's time is its longest run on one thread this frame (zox_sys_on_begin to zox_sys_on_end: its biggest
//      piece of work, what holds up the systems run with it); a system without one, flecs' time (multi threaded: its
//      cpu time over the workers, an estimate)
//  - the frame's systems time is the union of their spans (first thread's start to last thread's end), real time:
//      workers run a phase's systems back to back, their spans overlap
//  - tests render in software, so whole frames are slow, the systems' real time is the measure
//  - remembers the slowest frames and each system's slowest frame
//  - zox_tst_profile_log: the slowest frames with their slowest systems, the systems with the biggest frames
//  - also while playing: --profile logs every frame over zox_profile_spike_ms with its slowest systems
//      ("render" systems include waiting on the gpu)
#define zox_tst_profile_max_systems 2048
byte zox_profile_spikes = 0;
double zox_profile_spike_ms = 25;
#define zox_tst_profile_worst_frames 5
#define zox_tst_profile_top 3

typedef struct {
    entity system;
    double total;       // seconds, last seen
    double frame_ms;    // this frame
    double worst_ms;    // its slowest frame
    int worst_frame;
    double sum_ms;
    byte multi_threaded;
    int span;           // its zox_system_spans index, -1 none
    double unspanned_ms;    // flecs' time on frames it had no span (no zox_sys_on_begin / zox_sys_on_end)
    double phase_ms;    // its sum_ms when this phase began (--profile)
    double held_ms;     // its first start to its last end each frame summed (a multi threaded system's hold on the frame)
    double cpu_ms;      // its spans' runs summed (every thread), runs and rows (entities given): all frames
    double runs;
    double rows;
    double phase_cpu_ms, phase_runs, phase_rows, phase_held_ms;    // those when this phase began
} ZoxTstProfileSystem;

typedef struct {
    double ms;
    int frame;
    double wall_ms;     // the whole frame, rendering too
    double merge_ms;
    long adds, removes, deletes, sets, tables;
    char moved[512];
    double gap_ms;      // its largest gap between systems, after gap_after, before gap_before
    entity gap_after;
    entity gap_before;
    entity top[zox_tst_profile_top];
    double top_ms[zox_tst_profile_top];
} ZoxTstProfileFrame;

ZoxTstProfileSystem zox_tst_profile_systems[zox_tst_profile_max_systems];
int zox_tst_profile_systems_count = 0;
ZoxTstProfileFrame zox_tst_profile_frames[zox_tst_profile_worst_frames];
int zox_tst_profile_frame_index = 0;
double zox_tst_profile_last_ms = 0;
double zox_tst_profile_ecs_worst_ms = 0;    // the most time systems took in one frame
uintptr_t* zox_tst_profile_tables_before = NULL;   // last frame's tables (--profile)
int zox_tst_profile_tables_count = 0;
ZoxWorldTimes zox_tst_profile_world_last;
// observers (zox_observer_timings): their totals last frame, this frame, their slowest frame
double zox_tst_profile_observer_last[zox_observer_timings_max];
double zox_tst_profile_observer_frame[zox_observer_timings_max];
double zox_tst_profile_observer_worst[zox_observer_timings_max];
uint zox_tst_profile_observer_calls_last[zox_observer_timings_max];
ZoxObserverTiming zox_profile_observers_phase[zox_observer_timings_max];   // their totals when this phase began
ZoxIdCount zox_profile_ids_phase[zox_id_counts_max];    // each id's moves, the world's and the id counters' totals then
ZoxWorldTimes zox_profile_world_phase;
uint64_t zox_profile_id_calls_phase;
double zox_profile_id_ms_phase;

// every frame's accounting summed (zox_tst_profile_log averages it): the whole frame, its systems (spans' union), flecs'
//  merges (including their observers), and the rest; observers are reported too, but aren't subtracted twice
double zox_tst_profile_sum_wall = 0, zox_tst_profile_sum_systems = 0, zox_tst_profile_sum_merges = 0, zox_tst_profile_sum_observers = 0;
double zox_tst_profile_sum_commands = 0, zox_tst_profile_sum_merge_calls = 0, zox_tst_profile_sum_tables = 0;
double zox_tst_profile_sum_adds = 0, zox_tst_profile_sum_removes = 0, zox_tst_profile_sum_deletes = 0;
double zox_tst_profile_sum_sets = 0;
double zox_tst_profile_sum_observer_calls = 0;
double zox_tst_profile_sum_pipeline = 0;    // the pipeline's start (zoxp_dbg_begin) to the profiler's call
double zox_tst_profile_sum_progress = 0, zox_tst_profile_sum_rematch = 0;   // flecs' whole frame, its query rematching
int zox_tst_profile_sum_frames = 0;

// the test's own time this frame (a settle check walking every chunk), left out of the frame's time
double zox_tst_profile_excluded = 0;
zox_profile_part_t zox_profile_parts_phase[zox_profile_parts_max];   // the parts when this phase began
double zox_profile_self_ms = 0;     // the profiler's own work last frame (zox_tst_system), after its frame's time
double zox_profile_test_ms = 0;     // the test's checks last frame, the same


// this frame's system spans, their union is the systems' real time in it
#define zox_tst_profile_spans_max 2048
ulong zox_tst_profile_spans[zox_tst_profile_spans_max][3];   // begin, end, its system
int zox_tst_profile_spans_count = 0;

static inline void zox_tst_profile_span_add(ulong begin, ulong end, entity system) {
    if (zox_tst_profile_spans_count < zox_tst_profile_spans_max) {
        zox_tst_profile_spans[zox_tst_profile_spans_count][0] = begin;
        zox_tst_profile_spans[zox_tst_profile_spans_count][1] = end;
        zox_tst_profile_spans[zox_tst_profile_spans_count][2] = system;
        zox_tst_profile_spans_count++;
    }
}

static int zox_tst_profile_span_compare(const void* a, const void* b) {
    const ulong x = ((const ulong*) a)[0], y = ((const ulong*) b)[0];
    return x < y ? -1 : x > y;
}

// the frame's largest gap between systems' spans: no system running (flecs between them), after one, before the next
double zox_tst_profile_gap_ms = 0;
entity zox_tst_profile_gap_after = 0, zox_tst_profile_gap_before = 0;

// the union of this frame's spans in ms (overlaps once), its largest gap, then cleared
static inline double zox_tst_profile_spans_union() {
    qsort(zox_tst_profile_spans, zox_tst_profile_spans_count, sizeof(zox_tst_profile_spans[0]), zox_tst_profile_span_compare);
    ulong total = 0, begin = 0, end = 0;
    entity end_system = 0;
    zox_tst_profile_gap_ms = 0;
    for (int i = 0; i < zox_tst_profile_spans_count; i++) {
        if (i == 0 || zox_tst_profile_spans[i][0] > end) {
            if (i > 0 && (zox_tst_profile_spans[i][0] - end) / 1000.0 > zox_tst_profile_gap_ms) {
                zox_tst_profile_gap_ms = (zox_tst_profile_spans[i][0] - end) / 1000.0;
                zox_tst_profile_gap_after = end_system;
                zox_tst_profile_gap_before = (entity) zox_tst_profile_spans[i][2];
            }
            total += end - begin;
            begin = zox_tst_profile_spans[i][0];
            end = zox_tst_profile_spans[i][1];
            end_system = (entity) zox_tst_profile_spans[i][2];
        } else if (zox_tst_profile_spans[i][1] > end) {
            end = zox_tst_profile_spans[i][1];
            end_system = (entity) zox_tst_profile_spans[i][2];
        }
    }
    total += end - begin;
    zox_tst_profile_spans_count = 0;
    return total / 1000.0;
}

static void zox_tst_profile_system(ecs* world, entity system, double seconds, byte multi_threaded, void* ctx) {
    int* hint = (int*) ctx;
    ZoxTstProfileSystem* found = NULL;
    // systems come in the same order each frame, so the next one is likely the hint
    if (*hint < zox_tst_profile_systems_count && zox_tst_profile_systems[*hint].system == system) {
        found = &zox_tst_profile_systems[*hint];
    } else {
        for (int i = 0; i < zox_tst_profile_systems_count; i++) {
            if (zox_tst_profile_systems[i].system == system) {
                found = &zox_tst_profile_systems[i];
                *hint = i;
                break;
            }
        }
    }
    if (!found) {
        if (zox_tst_profile_systems_count >= zox_tst_profile_max_systems) {
            return;
        }
        *hint = zox_tst_profile_systems_count;
        found = &zox_tst_profile_systems[zox_tst_profile_systems_count++];
        *found = (ZoxTstProfileSystem) { .system = system, .total = seconds, .worst_frame = -1, .multi_threaded = multi_threaded,
            .span = zox_system_index(system) };
        (*hint)++;
        return;
    }
    // its span this frame (real time), else flecs' time
    zox_system_span* span = found->span >= 0 ? &zox_system_spans[found->span] : NULL;
    // (begin 0: not reset yet, the first frame)
    if (span && span->end && span->begin && span->begin < span->end) {
        found->frame_ms = span->slice / 1000.0;
        found->cpu_ms += span->total / 1000.0;
        found->held_ms += (span->end - span->begin) / 1000.0;
        found->runs += span->runs;
        found->rows += span->rows;
        zox_tst_profile_span_add(span->begin, span->end, system);
        zox_profile_export_system(zox_tst_profile_frame_index, found - zox_tst_profile_systems, span->begin, span->end,
            found->frame_ms, span->total / 1000.0, span->runs, span->rows, span->draws, span->indices);
    } else if (span && span->end) {
        found->frame_ms = 0;    // it ran, too quick to see
    } else {
        found->frame_ms = (seconds - found->total) * 1000.0 / (multi_threaded ? zox_worker_count(world) : 1);
        found->unspanned_ms += (seconds - found->total) * 1000.0;
        zox_profile_export_system(zox_tst_profile_frame_index, found - zox_tst_profile_systems, 0, 0, found->frame_ms,
            (seconds - found->total) * 1000.0, 0, 0, 0, 0);
    }
    if (span) {
        span->begin = (ulong) -1;
        span->end = 0;
        span->slice = 0;
        span->total = 0;
        span->runs = 0;
        span->rows = 0;
        span->draws = 0;
        span->indices = 0;
    }
    found->total = seconds;
    found->sum_ms += found->frame_ms;
    if (found->frame_ms > found->worst_ms) {
        found->worst_ms = found->frame_ms;
        found->worst_frame = zox_tst_profile_frame_index;
    }
    (*hint)++;
}

// --profile's phases (the game's state: menu, loading, playing; a test's stages), each reported when it ends
//  (zox_profile_set_phase): its frames, fps and lows, an average frame (systems, flecs, its syncs and merges), every
//  system's total, the 1% low frames by system, and snapshots of its slowest frames: one frame's timings, all of them
#define zox_profile_list_systems 40      // a phase's slowest systems listed (0.005ms a frame and up)
#define zox_profile_frame_tops 4        // a frame's slowest systems, kept for the phase's 1% lows
#define zox_profile_snapshots 3         // a phase's slowest frames, a snapshot each
#define zox_profile_snapshot_systems 10 // a snapshot's slowest systems, its line's length

// a frame's timings: flecs' world counters, the frame's own times
typedef struct {
    int frame;
    double wall_ms;         // the whole frame, rendering and gpu waits too
    double systems_ms;      // its systems' spans' union (real time, overlaps once)
    double flecs_ms;        // flecs' progress: systems, syncs, merges, its own work between
    double merges_ms;       // syncs: deferred commands merged into tables (their observers in it)
    double observers_ms;
    double rematch_ms;      // cached queries matched again to new tables
    double self_ms;         // the profiler's own work (the last frame's end, between frames: not the game's)
    double test_ms;         // a test's checks, the same (less what it excluded, zox_tst_frames_exclude: off the wall already)
    double gpu_wait_ms;     // the cpu waiting on the gpu (fences, readbacks: zox_gpu_waited), inside systems' spans too
    double gpu_wait_longest_ms;
    const char* gpu_wait_longest;   // where the longest wait was (a snapshot's)
    long merges, tables, commands, observer_calls;
} ZoxProfileTimes;

typedef struct {
    double wall_ms;
    short systems[zox_profile_frame_tops];     // zox_tst_profile_systems indices, -1 none
    float systems_ms[zox_profile_frame_tops];
} ZoxProfileFrameTop;

typedef struct {
    ZoxProfileTimes times;
    short systems[zox_profile_snapshot_systems];
    float systems_ms[zox_profile_snapshot_systems];
} ZoxProfileSnapshot;

typedef struct {
    char name[16];
    int frames, over_33, over_100;
    double slowest_ms;
    ZoxProfileTimes sum;        // every frame's timings summed (frame unused)
    ZoxProfileFrameTop* tops;   // every frame: its time and slowest systems (grows)
    int tops_capacity;
    ZoxProfileSnapshot snapshots[zox_profile_snapshots];    // the slowest first
} ZoxProfilePhase;
ZoxProfilePhase zox_profile_phase = { .name = "run" };

// a frame's systems, the slowest [count] into systems / systems_ms (-1 past the ones that ran)
static inline void zox_profile_slowest_systems(short* systems, float* systems_ms, int count) {
    for (int t = 0; t < count; t++) {
        systems[t] = -1;
        systems_ms[t] = 0;
    }
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        const float ms = zox_tst_profile_systems[i].frame_ms;
        for (int t = 0; t < count; t++) {
            if (ms > systems_ms[t]) {
                for (int k = count - 1; k > t; k--) {
                    systems[k] = systems[k - 1];
                    systems_ms[k] = systems_ms[k - 1];
                }
                systems[t] = i;
                systems_ms[t] = ms;
                break;
            }
        }
    }
}

static inline void zox_profile_phase_frame(const ZoxProfileTimes* t) {
    ZoxProfilePhase* p = &zox_profile_phase;
    if (p->frames == p->tops_capacity) {
        p->tops_capacity = p->tops_capacity ? p->tops_capacity * 2 : 1024;
        p->tops = realloc(p->tops, p->tops_capacity * sizeof(ZoxProfileFrameTop));
    }
    ZoxProfileFrameTop* top = &p->tops[p->frames++];
    top->wall_ms = t->wall_ms;
    zox_profile_slowest_systems(top->systems, top->systems_ms, zox_profile_frame_tops);
    p->sum.wall_ms += t->wall_ms;
    p->sum.systems_ms += t->systems_ms;
    p->sum.flecs_ms += t->flecs_ms;
    p->sum.merges_ms += t->merges_ms;
    p->sum.observers_ms += t->observers_ms;
    p->sum.rematch_ms += t->rematch_ms;
    p->sum.gpu_wait_ms += t->gpu_wait_ms;
    p->sum.self_ms += t->self_ms;
    p->sum.test_ms += t->test_ms;
    p->sum.merges += t->merges;
    p->sum.tables += t->tables;
    p->sum.commands += t->commands;
    p->sum.observer_calls += t->observer_calls;
    p->slowest_ms = fmax(p->slowest_ms, t->wall_ms);
    p->over_33 += t->wall_ms > 33.3;
    p->over_100 += t->wall_ms > 100;
    // a snapshot if it's among the phase's slowest
    for (int s = 0; s < zox_profile_snapshots; s++) {
        if (t->wall_ms > p->snapshots[s].times.wall_ms) {
            for (int k = zox_profile_snapshots - 1; k > s; k--) {
                p->snapshots[k] = p->snapshots[k - 1];
            }
            p->snapshots[s].times = *t;
            zox_profile_slowest_systems(p->snapshots[s].systems, p->snapshots[s].systems_ms, zox_profile_snapshot_systems);
            break;
        }
    }
}

static int zox_profile_top_compare(const void* a, const void* b) {
    const double x = ((const ZoxProfileFrameTop*) a)->wall_ms, y = ((const ZoxProfileFrameTop*) b)->wall_ms;
    return x < y ? -1 : x > y ? 1 : 0;
}

// one frame's (or an average frame's) timings, a line
static inline void zox_profile_log_times(const char* phase, const char* what, const ZoxProfileTimes* t, double per) {
    char longest[96] = "";
    if (per == 1 && t->gpu_wait_longest_ms >= 0.1) {
        snprintf(longest, sizeof(longest), ", longest [%s] [%.2fms]", t->gpu_wait_longest, t->gpu_wait_longest_ms);
    }
    zox_log("[profile] report [%s]: %s [%.2fms]: systems [%.2fms] (gpu waits in them [%.2fms]%s) flecs [%.2fms] (syncs [%.1f] "
        "merges [%.2fms] observers [%.2fms] rematch [%.2fms] its own [%.2fms]) between frames [%.2fms] (the profiler "
        "[%.2fms] the test [%.2fms]); tables made [%.1f] commands [%.0f] observer calls [%.0f]", phase, what, t->wall_ms / per,
        t->systems_ms / per, t->gpu_wait_ms / per, longest, t->flecs_ms / per, t->merges / per, t->merges_ms / per,
        t->observers_ms / per, t->rematch_ms / per, (t->flecs_ms - t->systems_ms - t->merges_ms) / per,
        (t->wall_ms - t->flecs_ms) / per, t->self_ms / per, t->test_ms / per,
        t->tables / per, t->commands / per, t->observer_calls / per);
}

void zox_profile_phase_report(ecs* world) {
    ZoxProfilePhase* p = &zox_profile_phase;
    if (!zox_profile_spikes || !p->frames) {
        return;
    }
    // frames: fps, median, the 1% lows (the slowest 1% of frames, at least one)
    qsort(p->tops, p->frames, sizeof(ZoxProfileFrameTop), zox_profile_top_compare);
    const int lows = p->frames / 100 > 0 ? p->frames / 100 : 1;
    double lows_ms = 0;
    for (int f = p->frames - lows; f < p->frames; f++) {
        lows_ms += p->tops[f].wall_ms;
    }
    // the game alone: the profiler's and test's own work taken off (between frames, see the average frame)
    const double game_ms = p->sum.wall_ms - p->sum.self_ms - p->sum.test_ms;
    zox_log("[profile] report [%s]: [%i] frames, fps [%.1f] (the game alone [%.1f]) 1%% low [%.1f], median [%.2fms], "
        "over 33ms [%i], over 100ms [%i], slowest [%.0fms]", p->name, p->frames, 1000.0 * p->frames / p->sum.wall_ms,
        game_ms > 0 ? 1000.0 * p->frames / game_ms : 0, 1000.0 * lows / lows_ms, p->tops[p->frames / 2].wall_ms,
        p->over_33, p->over_100, p->slowest_ms);
    zox_profile_log_times(p->name, "an average frame", &p->sum, p->frames);
    // every system's time in the phase, the slowest first
    int shown[zox_profile_list_systems];
    int shown_count = 0;
    double shown_ms = 0, all_ms = 0;
    int ran = 0;
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        const double ms = zox_tst_profile_systems[i].sum_ms - zox_tst_profile_systems[i].phase_ms;
        all_ms += ms;
        ran += ms > 0;
    }
    for (int n = 0; n < zox_profile_list_systems; n++) {
        int best = -1;
        double best_ms = 0.005 * p->frames;    // 0.005ms a frame and up
        for (int i = 0; i < zox_tst_profile_systems_count; i++) {
            const double ms = zox_tst_profile_systems[i].sum_ms - zox_tst_profile_systems[i].phase_ms;
            byte taken = 0;
            for (int k = 0; k < shown_count; k++) {
                taken |= shown[k] == i;
            }
            if (!taken && ms > best_ms) {
                best = i;
                best_ms = ms;
            }
        }
        if (best < 0) {
            break;
        }
        shown[shown_count++] = best;
        shown_ms += best_ms;
        const ZoxTstProfileSystem* system = &zox_tst_profile_systems[best];
        zox_log("[profile] report [%s]: %9.0fms %6.2fms a frame  %s (held [%.2fms] cpu [%.2fms] runs [%.1f] rows [%.0f] a "
            "frame)", p->name, best_ms, best_ms / p->frames, zox_get_name(system->system),
            (system->held_ms - system->phase_held_ms) / p->frames, (system->cpu_ms - system->phase_cpu_ms) / p->frames,
            (system->runs - system->phase_runs) / p->frames, (system->rows - system->phase_rows) / p->frames);
    }
    zox_log("[profile] report [%s]: %9.0fms %6.2fms a frame  the other [%i] systems that ran (of [%i])", p->name,
        all_ms - shown_ms, (all_ms - shown_ms) / p->frames, ran - shown_count, zox_tst_profile_systems_count);
    // parts: named steps inside systems (zox_profile_part), their time since the phase began
    if (zox_profile_parts_count) {
        char line[1024];
        int length = snprintf(line, sizeof(line), "[profile] report [%s]: parts, ms (runs) a frame:", p->name);
        for (int i = 0; i < zox_profile_parts_count && length < (int) sizeof(line) - 80; i++) {
            const zox_profile_part_t* part = &zox_profile_parts[i];
            const double ms = (part->total - zox_profile_parts_phase[i].total) / 1000.0;
            const uint runs = part->runs - zox_profile_parts_phase[i].runs;
            if (runs) {
                length += snprintf(line + length, sizeof(line) - length, " %s [%.3f] (%.1f),", part->name,
                    ms / p->frames, (double) runs / p->frames);
            }
        }
        zox_log("%s", line);
    }
    // observers: the slowest (zox_observer's, timed while profiling), their time and calls since the phase began
    {
        double shown_observer_ms[8];
        int shown_observers[8], shown_observers_count = 0;
        for (int n = 0; n < 8; n++) {
            int best = -1;
            double best_ms = 0.005 * p->frames;
            for (int i = 0; i < zox_observer_timings_count; i++) {
                const double ms = zox_observer_timings[i].total_ms - zox_profile_observers_phase[i].total_ms;
                byte taken = 0;
                for (int j = 0; j < shown_observers_count; j++) {
                    taken |= shown_observers[j] == i;
                }
                if (!taken && ms > best_ms) {
                    best = i;
                    best_ms = ms;
                }
            }
            if (best < 0) {
                break;
            }
            shown_observer_ms[shown_observers_count] = best_ms;
            shown_observers[shown_observers_count++] = best;
        }
        if (shown_observers_count) {
            char line[1024];
            int length = snprintf(line, sizeof(line), "[profile] report [%s]: observers, ms (calls) a frame:", p->name);
            for (int n = 0; n < shown_observers_count && length < (int) sizeof(line) - 80; n++) {
                const int i = shown_observers[n];
                length += snprintf(line + length, sizeof(line) - length, " %s [%.3f] (%.1f),",
                    zox_observer_timings[i].name, shown_observer_ms[n] / p->frames,
                    (double) (zox_observer_timings[i].calls - zox_profile_observers_phase[i].calls) / p->frames);
            }
            zox_log("%s", line);
        }
    }
    // flecs: its commands by kind, its observer calls (ours, the profiler's id counters, its own), the ids moved most
    {
        const ZoxWorldTimes now = zox_world_times(world);
        const ZoxWorldTimes* was = &zox_profile_world_phase;
        double ours = 0;
        for (int i = 0; i < zox_observer_timings_count; i++) {
            ours += zox_observer_timings[i].calls - zox_profile_observers_phase[i].calls;
        }
        const double counters = (double) (zox_id_count_calls - zox_profile_id_calls_phase);
        const double f = p->frames;
        zox_log("[profile] report [%s]: flecs, a frame: adds [%.0f] removes [%.0f] sets [%.0f] deletes [%.0f] merge calls "
            "[%.1f] tables made [%.2f] observer calls [%.0f] (ours [%.0f] the profiler's id counters [%.0f] [%.2fms] "
            "flecs' own [%.0f])", p->name, (now.adds - was->adds) / f, (now.removes - was->removes) / f,
            (now.sets - was->sets) / f, (now.deletes - was->deletes) / f, (now.merges - was->merges) / f,
            (now.tables - was->tables) / f, (now.observers - was->observers) / f, ours / f, counters / f,
            (zox_id_count_ms - zox_profile_id_ms_phase) / f, (now.observers - was->observers - ours - counters) / f);
        if (zox_id_counts_on) {
            char moved[1024];
            zox_count_ids_since(world, zox_profile_ids_phase, moved, sizeof(moved), 10);
            zox_log("[profile] report [%s]: moved most (adds, removes): %s", p->name, moved);
        }
    }
    // modules: their systems' time summed, by the top module that owns them (a system's scope, up to the root's child)
    {
        entity modules[zox_tst_profile_max_systems];
        double modules_ms[zox_tst_profile_max_systems];
        int modules_count = 0;
        for (int i = 0; i < zox_tst_profile_systems_count; i++) {
            const double ms = zox_tst_profile_systems[i].sum_ms - zox_tst_profile_systems[i].phase_ms;
            if (ms <= 0) {
                continue;
            }
            entity module = zox_get_parent(world, zox_tst_profile_systems[i].system);
            while (module && zox_get_parent(world, module)) {
                module = zox_get_parent(world, module);
            }
            int m = 0;
            while (m < modules_count && modules[m] != module) {
                m++;
            }
            if (m == modules_count) {
                modules[modules_count] = module;
                modules_ms[modules_count++] = 0;
            }
            modules_ms[m] += ms;
        }
        char line[1024];
        int length = snprintf(line, sizeof(line), "[profile] report [%s]: modules, ms a frame:", p->name);
        for (int n = 0; n < 12 && length < (int) sizeof(line) - 64; n++) {
            int best = -1;
            for (int m = 0; m < modules_count; m++) {
                if (modules_ms[m] > 0 && (best < 0 || modules_ms[m] > modules_ms[best])) {
                    best = m;
                }
            }
            if (best < 0) {
                break;
            }
            length += snprintf(line + length, sizeof(line) - length, " %s [%.2f],",
                modules[best] ? zox_get_name(modules[best]) : "root", modules_ms[best] / p->frames);
            modules_ms[best] = 0;
        }
        zox_log("%s", line);
    }
    // the 1% lows by system: each system's time in those frames (their slowest systems), a frame
    double low_ms[zox_tst_profile_max_systems] = { 0 };
    for (int f = p->frames - lows; f < p->frames; f++) {
        for (int t = 0; t < zox_profile_frame_tops; t++) {
            if (p->tops[f].systems[t] >= 0) {
                low_ms[p->tops[f].systems[t]] += p->tops[f].systems_ms[t];
            }
        }
    }
    char line[1024];
    int length = snprintf(line, sizeof(line), "[profile] report [%s]: 1%% lows, [%i] frames at [%.1fms]:", p->name, lows,
        lows_ms / lows);
    for (int n = 0; n < 6; n++) {
        int best = -1;
        for (int i = 0; i < zox_tst_profile_systems_count; i++) {
            if (low_ms[i] > 0 && (best < 0 || low_ms[i] > low_ms[best])) {
                best = i;
            }
        }
        if (best < 0 || length > (int) sizeof(line) - 96) {
            break;
        }
        length += snprintf(line + length, sizeof(line) - length, " %s [%.2fms],", zox_get_name(zox_tst_profile_systems[best].system),
            low_ms[best] / lows);
        low_ms[best] = 0;
    }
    zox_log("%s", line);
    // snapshots: the slowest frames' timings, each
    for (int s = 0; s < zox_profile_snapshots; s++) {
        const ZoxProfileSnapshot* snapshot = &p->snapshots[s];
        if (snapshot->times.wall_ms <= 0) {
            break;
        }
        char what[32];
        snprintf(what, sizeof(what), "frame [%i]", snapshot->times.frame);
        zox_profile_log_times(p->name, what, &snapshot->times, 1);
        length = snprintf(line, sizeof(line), "[profile] report [%s]: frame [%i]'s systems:", p->name, snapshot->times.frame);
        for (int t = 0; t < zox_profile_snapshot_systems && snapshot->systems[t] >= 0 && length < (int) sizeof(line) - 96; t++) {
            length += snprintf(line + length, sizeof(line) - length, " %s [%.2fms],",
                zox_get_name(zox_tst_profile_systems[snapshot->systems[t]].system), snapshot->systems_ms[t]);
        }
        zox_log("%s", line);
    }
}

byte zox_profile_phases_named = 0;     // a test names its phases (its stages): the game's state doesn't

static inline void zox_profile_phase_begin(ecs* world, const char* name) {
    if (!zox_profile_spikes || !strcmp(zox_profile_phase.name, name)) {
        return;
    }
    zox_profile_phase_report(world);
    ZoxProfileFrameTop* tops = zox_profile_phase.tops;
    const int capacity = zox_profile_phase.tops_capacity;
    zox_profile_phase = (ZoxProfilePhase) { .tops = tops, .tops_capacity = capacity };
    snprintf(zox_profile_phase.name, sizeof(zox_profile_phase.name), "%s", name);
    for (int i = 0; i < zox_profile_parts_count; i++) {
        zox_profile_parts_phase[i] = zox_profile_parts[i];
    }
    for (int i = 0; i < zox_observer_timings_count; i++) {
        zox_profile_observers_phase[i] = zox_observer_timings[i];
    }
    memcpy(zox_profile_ids_phase, zox_id_totals, sizeof(zox_profile_ids_phase));
    zox_profile_world_phase = zox_world_times(world);
    zox_profile_id_calls_phase = zox_id_count_calls;
    zox_profile_id_ms_phase = zox_id_count_ms;
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        ZoxTstProfileSystem* system = &zox_tst_profile_systems[i];
        system->phase_ms = system->sum_ms;
        system->phase_cpu_ms = system->cpu_ms;
        system->phase_held_ms = system->held_ms;
        system->phase_runs = system->runs;
        system->phase_rows = system->rows;
    }
}

// a test's stage as the phase (perf_terrain: load, idle, stream): the last one's report, then its counts start again
void zox_profile_set_phase(ecs* world, const char* name) {
    zox_profile_phases_named = 1;
    zox_profile_phase_begin(world, name);
}

// the game's state as the phase (src/games/sys/state.c: menu, loading, playing), unless a test names its own
void zox_profile_set_game_phase(ecs* world, const char* name) {
    if (!zox_profile_phases_named) {
        zox_profile_phase_begin(world, name);
    }
}

// the engine's loop ended (closed, ctrl + c, a test's end): the last phase's report
void zox_profile_end(ecs* world) {
    zox_profile_phase_report(world);
    free(zox_profile_phase.tops);
    zox_profile_phase.tops = NULL;
    zox_profile_phase.tops_capacity = 0;
    zox_profile_phase.frames = 0;
}

// when this frame's pipeline started (zox_profile_frame_begin_system, zoxp_dbg_begin)
double zox_tst_profile_frame_start = 0;

void zox_tst_profile_frame(ecs* world) {
    static uint profiled_run = UINT32_MAX;    // once a frame: a test's call and --profile's (zox_profile_update)
    if (profiled_run == ecs_run_count) {
        return;
    }
    profiled_run = ecs_run_count;
    if (!zox_tst_profile_frame_index && !zox_tst_profile_systems_count) {
        zox_measure_system_times(world);
    }
    const double now = get_time_ms();
    const double excluded_ms = zox_tst_profile_excluded;
    const double frame_ms = zox_tst_profile_last_ms ? now - zox_tst_profile_last_ms - excluded_ms : 0;
    zox_tst_profile_excluded = 0;
    zox_tst_profile_last_ms = now;
    int hint = 0;
    zox_each_system_time(world, zox_tst_profile_system, &hint);
    const ZoxWorldTimes world_times = zox_world_times(world);
    const double merge_ms = (world_times.merge - zox_tst_profile_world_last.merge) * 1000.0;
    const double emit_ms = (world_times.emit - zox_tst_profile_world_last.emit) * 1000.0;
    // the pipeline so far (zoxp_dbg_begin to here), flecs' own frame total is only set after the frame; a test's
    //  excluded time (zox_tst_frames_exclude) ran after the last one, it's in the wall time only
    const double ecs_frame_ms = zox_tst_profile_frame_start ? now - zox_tst_profile_frame_start : 0;
    const double gpu_wait_ms = zox_gpu_wait_ms, gpu_wait_longest_ms = zox_gpu_wait_longest_ms;
    const char* gpu_wait_longest = zox_gpu_wait_longest;
    zox_gpu_wait_ms = zox_gpu_wait_longest_ms = 0;
    zox_gpu_wait_longest = "";
    const ZoxWorldTimes last = zox_tst_profile_world_last;
    zox_tst_profile_world_last = world_times;
    int top_observers[zox_tst_profile_top] = { -1, -1, -1 };
    for (int i = 0; i < zox_observer_timings_count; i++) {
        const double total = zox_observer_timings[i].total_ms;
        const double ms = total - zox_tst_profile_observer_last[i];
        zox_tst_profile_observer_last[i] = total;
        zox_tst_profile_observer_frame[i] = ms;
        const uint calls = zox_observer_timings[i].calls;
        zox_profile_export_observer(zox_tst_profile_frame_index, zox_observer_timings[i].name, ms, calls - zox_tst_profile_observer_calls_last[i]);
        zox_tst_profile_observer_calls_last[i] = calls;
        if (zox_tst_profile_frame_index >= 2 && ms > zox_tst_profile_observer_worst[i]) {
            zox_tst_profile_observer_worst[i] = ms;
        }
        for (int t = 0; t < zox_tst_profile_top; t++) {
            if (top_observers[t] < 0 || ms > zox_tst_profile_observer_frame[top_observers[t]]) {
                for (int k = zox_tst_profile_top - 1; k > t; k--) {
                    top_observers[k] = top_observers[k - 1];
                }
                top_observers[t] = i;
                break;
            }
        }
    }
    zox_tst_profile_frame_index++;
    if (zox_tst_profile_frame_index < 3) {
        return; // the first frames only set totals
    }
    // the frame's slowest systems
    ZoxTstProfileFrame frame = { .ms = frame_ms, .wall_ms = frame_ms, .frame = zox_tst_profile_frame_index };
    double ecs_ms = 0;
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        const ZoxTstProfileSystem* s = &zox_tst_profile_systems[i];
        ecs_ms += s->frame_ms;
        for (int t = 0; t < zox_tst_profile_top; t++) {
            if (s->frame_ms > frame.top_ms[t]) {
                for (int k = zox_tst_profile_top - 1; k > t; k--) {
                    frame.top[k] = frame.top[k - 1];
                    frame.top_ms[k] = frame.top_ms[k - 1];
                }
                frame.top[t] = s->system;
                frame.top_ms[t] = s->frame_ms;
                break;
            }
        }
    }
    // real time: the spans' union (overlapping systems once), plus systems without spans
    // the frame's time before its first system and after its last (flecs' own, a thread descheduled, the os)
    ulong window_begin = (ulong) -1, window_end = 0;
    for (int i = 0; i < zox_tst_profile_spans_count; i++) {
        window_begin = zox_tst_profile_spans[i][0] < window_begin ? zox_tst_profile_spans[i][0] : window_begin;
        window_end = zox_tst_profile_spans[i][1] > window_end ? zox_tst_profile_spans[i][1] : window_end;
    }
    const double window_ms = window_end > window_begin ? (window_end - window_begin) / 1000.0 : 0;
    const double outside_ms = window_ms > 0 && frame_ms > window_ms ? frame_ms - window_ms : 0;
    const double spans_ms = zox_tst_profile_spans_union();
    double unspanned_ms = 0;
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        const ZoxTstProfileSystem* s = &zox_tst_profile_systems[i];
        unspanned_ms += s->span < 0 ? s->frame_ms : 0;
    }
    ecs_ms = spans_ms + unspanned_ms;
    zox_profile_export_frame(world, zox_tst_profile_frame_index - 1, frame_ms, ecs_ms, merge_ms, emit_ms,
        (world_times.adds - last.adds) + (world_times.removes - last.removes) + (world_times.deletes - last.deletes) +
        (world_times.sets - last.sets), world_times.adds - last.adds, world_times.removes - last.removes,
        world_times.sets - last.sets, world_times.deletes - last.deletes, world_times.tables - last.tables,
        gpu_wait_ms, gpu_wait_longest, outside_ms, zox_tst_profile_gap_ms,
        zox_tst_profile_gap_after ? zox_get_name(zox_tst_profile_gap_after) : "-",
        (world_times.frame - last.frame) * 1000.0, world_times.merges - last.merges, (world_times.rematch - last.rematch) * 1000.0);
    if (frame_ms > 0) {
        zox_tst_profile_sum_wall += frame_ms;
        zox_tst_profile_sum_systems += ecs_ms;
        zox_tst_profile_sum_merges += merge_ms;
        zox_tst_profile_sum_observers += emit_ms;
        zox_tst_profile_sum_pipeline += ecs_frame_ms;
        // the test's own time ran inside flecs' frame too
        zox_tst_profile_sum_progress += (world_times.frame - last.frame) * 1000.0 - excluded_ms;
        zox_tst_profile_sum_rematch += (world_times.rematch - last.rematch) * 1000.0;
        zox_tst_profile_sum_commands += (world_times.adds - last.adds) + (world_times.removes - last.removes) +
            (world_times.deletes - last.deletes) + (world_times.sets - last.sets);
        zox_tst_profile_sum_adds += world_times.adds - last.adds;
        zox_tst_profile_sum_removes += world_times.removes - last.removes;
        zox_tst_profile_sum_deletes += world_times.deletes - last.deletes;
        zox_tst_profile_sum_sets += world_times.sets - last.sets;
        zox_tst_profile_sum_merge_calls += world_times.merges - last.merges;
        zox_tst_profile_sum_tables += world_times.tables - last.tables;
        zox_tst_profile_sum_observer_calls += world_times.observers - last.observers;
        zox_tst_profile_sum_frames++;
    }
    zox_tst_profile_ecs_worst_ms = fmax(zox_tst_profile_ecs_worst_ms, ecs_ms);
    frame.ms = ecs_ms;
    frame.merge_ms = merge_ms;
    frame.adds = world_times.adds - last.adds;
    frame.removes = world_times.removes - last.removes;
    frame.deletes = world_times.deletes - last.deletes;
    frame.sets = world_times.sets - last.sets;
    frame.tables = world_times.tables - last.tables;
    frame.gap_ms = zox_tst_profile_gap_ms;
    frame.gap_after = zox_tst_profile_gap_after;
    frame.gap_before = zox_tst_profile_gap_before;
    if (zox_profile_spikes && frame_ms > 0) {
        const ZoxProfileTimes times = { .frame = zox_tst_profile_frame_index, .wall_ms = frame_ms, .systems_ms = ecs_ms,
            .flecs_ms = ecs_frame_ms, .merges_ms = merge_ms, .observers_ms = emit_ms,
            .self_ms = zox_profile_self_ms, .test_ms = fmax(0, zox_profile_test_ms - excluded_ms), .gpu_wait_ms = gpu_wait_ms, .gpu_wait_longest_ms = gpu_wait_longest_ms, .gpu_wait_longest = gpu_wait_longest,
            .rematch_ms = (world_times.rematch - last.rematch) * 1000.0, .merges = world_times.merges - last.merges,
            .tables = world_times.tables - last.tables, .observer_calls = world_times.observers - last.observers,
            .commands = (world_times.adds - last.adds) + (world_times.removes - last.removes) +
                (world_times.deletes - last.deletes) + (world_times.sets - last.sets) };
        zox_profile_phase_frame(&times);
    }
    // --profile: a slow frame while playing is logged with its slowest systems
    if (zox_profile_spikes && frame.wall_ms > zox_profile_spike_ms) {
        zox_log("[profile] frame [%i] took [%.1fms], ecs [%.1fms] merges [%.1fms] observers [%.1fms], systems [%.1fms]: %s [%.1fms], %s [%.1fms], %s [%.1fms]",
            frame.frame, frame.wall_ms, ecs_frame_ms, merge_ms, emit_ms, ecs_ms,
            frame.top[0] ? zox_get_name(frame.top[0]) : "-", frame.top_ms[0],
            frame.top[1] ? zox_get_name(frame.top[1]) : "-", frame.top_ms[1],
            frame.top[2] ? zox_get_name(frame.top[2]) : "-", frame.top_ms[2]);
        for (int t = 0; t < zox_tst_profile_top; t++) {
            const int o = top_observers[t];
            if (o >= 0 && zox_tst_profile_observer_frame[o] > 0.5) {
                zox_log("[profile]   observer %s [%.1fms]", zox_observer_timings[o].name, zox_tst_profile_observer_frame[o]);
            }
        }
        // the families of the tables this frame made (each new table notifies every observer)
        if (zox_tst_profile_tables_before) {
            static char families[64][zox_table_family_length];
            static int counts[64];
            int total = 0;
            const int count = zox_new_table_families(world, zox_tst_profile_tables_before, zox_tst_profile_tables_count, families, counts, 64, &total);
            for (int f = 0; f < count && f < 3; f++) {
                const int length = (int) strlen(families[f]);
                zox_log("[profile]   new tables [%i]: %.90s ... %.150s", counts[f], families[f], families[f] + (length > 150 ? length - 150 : 0));
            }
        }
        {
            static char spawned[1024];
            zox_count_spawned_prefabs(world, spawned, sizeof(spawned), 8);
            zox_log("[profile]   spawned most: %.400s", spawned);
        }
        {
            static char top_ids[1024];
            zox_count_ids_top(world, top_ids, sizeof(top_ids), 8);
            zox_log("[profile]   moved most: %.400s", top_ids);
        }
        zox_log("[profile]   commands: adds [%li] removes [%li] deletes [%li] sets [%li], observers ran [%li], tables made [%li]",
            (long) (world_times.adds - last.adds), (long) (world_times.removes - last.removes), (long) (world_times.deletes - last.deletes),
            (long) (world_times.sets - last.sets), (long) (world_times.observers - last.observers), (long) (world_times.tables - last.tables));
    }
    if (!(zox_profile_spikes && frame.wall_ms > zox_profile_spike_ms)) {
        zox_count_ids_top(world, frame.moved, sizeof(frame.moved), 8);
    }
    // the tables now, the next frame's new ones are what it made (only with --profile, it's a scan)
    if (zox_profile_spikes) {
        if (zox_tst_profile_tables_before) {
            free(zox_tst_profile_tables_before);
        }
        zox_tst_profile_tables_before = zox_tables_snapshot(world, &zox_tst_profile_tables_count);
    }
    // keep the slowest frames
    for (int w = 0; w < zox_tst_profile_worst_frames; w++) {
        if (frame.ms > zox_tst_profile_frames[w].ms) {
            for (int k = zox_tst_profile_worst_frames - 1; k > w; k--) {
                zox_tst_profile_frames[k] = zox_tst_profile_frames[k - 1];
            }
            zox_tst_profile_frames[w] = frame;
            break;
        }
    }
}

// sorts indices, not the systems: reports keep indices into them (a phase's tops and snapshots)
static int zox_tst_profile_compare(const void* a, const void* b) {
    const double x = zox_tst_profile_systems[*(const int*) a].worst_ms;
    const double y = zox_tst_profile_systems[*(const int*) b].worst_ms;
    return x < y ? 1 : x > y ? -1 : 0;
}

// the systems whose names have word in them, their time summed over the profiled frames (i.e. "light": the lights')
void zox_tst_profile_log_matching(ecs* world, const char* name, const char* word) {
    double total = 0;
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        const ZoxTstProfileSystem* s = &zox_tst_profile_systems[i];
        const char* system_name = zox_get_name(s->system);
        if (!system_name || !strstr(system_name, word) || s->sum_ms <= 0) {
            continue;
        }
        total += s->sum_ms;
        zox_log("[tst] [metric] %s %s systems: %s [%.1fms]", name, word, system_name, s->sum_ms);
    }
    zox_log("[tst] [metric] %s %s systems total [%.1fms] over [%i] frames", name, word, total, zox_tst_profile_frame_index);
}

void zox_tst_profile_log(ecs* world, const char* name) {
    zox_log("[tst] [metric] %s frames [%i], workers [%i], slowest frame of systems [%.1fms] (real time, est)", name,
        zox_tst_profile_frame_index, zox_worker_count(world), zox_tst_profile_ecs_worst_ms);
    if (zox_tst_profile_sum_frames) {
        const double n = zox_tst_profile_sum_frames;
        const double wall = zox_tst_profile_sum_wall / n, systems = zox_tst_profile_sum_systems / n;
        const double merges = zox_tst_profile_sum_merges / n, observers = zox_tst_profile_sum_observers / n;
        zox_log("[tst] [metric] %s an average frame [%.2fms]: systems [%.2fms] merges [%.2fms] observers [%.2fms] "
            "the rest [%.2fms] (merge time includes its observers; outside observers and rendering are in the rest)",
            name, wall, systems, merges, observers, wall - systems - merges);
        const double progress = zox_tst_profile_sum_progress / n, rematch = zox_tst_profile_sum_rematch / n;
        zox_log("[tst] [metric] %s an average frame: flecs' progress [%.2fms] (its query rematching [%.2fms]), outside flecs [%.2fms]",
            name, progress, rematch, wall - progress);
        zox_log("[tst] [metric] %s an average frame's flecs changes: commands [%.1f] add [%.1f] remove [%.1f] "
            "set [%.1f] delete [%.1f] merge calls [%.1f] observer calls [%.1f] new tables [%.2f]", name,
            zox_tst_profile_sum_commands / n, zox_tst_profile_sum_adds / n, zox_tst_profile_sum_removes / n,
            zox_tst_profile_sum_sets / n, zox_tst_profile_sum_deletes / n, zox_tst_profile_sum_merge_calls / n,
            zox_tst_profile_sum_observer_calls / n, zox_tst_profile_sum_tables / n);
    }
    for (int w = 0; w < zox_tst_profile_worst_frames && zox_tst_profile_frames[w].ms > 0; w++) {
        const ZoxTstProfileFrame* f = &zox_tst_profile_frames[w];
        zox_log("[tst] [metric] %s slow frame [%i] systems [%.1fms]: %s [%.1fms], %s [%.1fms], %s [%.1fms]", name, f->frame, f->ms,
            f->top[0] ? zox_get_name(f->top[0]) : "-", f->top_ms[0],
            f->top[1] ? zox_get_name(f->top[1]) : "-", f->top_ms[1],
            f->top[2] ? zox_get_name(f->top[2]) : "-", f->top_ms[2]);
        zox_log("[tst] [metric] %s slow frame [%i] took [%.1fms], its largest gap between systems [%.1fms]: after %s, before %s",
            name, f->frame, f->wall_ms, f->gap_ms, f->gap_after ? zox_get_name(f->gap_after) : "-",
            f->gap_before ? zox_get_name(f->gap_before) : "-");
        zox_log("[tst] [metric] %s slow frame [%i] changes: merge [%.2fms] add [%li] remove [%li] set [%li] delete [%li] "
            "new tables [%li]; moved most: %.240s", name, f->frame, f->merge_ms, f->adds, f->removes, f->sets,
            f->deletes, f->tables, f->moved);
    }
    // what moved entities between tables most (adds and removes, each a table move and observer checks)
    {
        static char top_ids[2048];
        zox_count_ids_totals(world, top_ids, sizeof(top_ids), 14);
        zox_log("[tst] [metric] %s moved most: %.400s", name, top_ids);
    }
    // the observers with the slowest frames
    for (int n = 0; n < 8; n++) {
        int best = -1;
        for (int i = 0; i < zox_observer_timings_count; i++) {
            if (zox_tst_profile_observer_worst[i] > 0 && (best < 0 || zox_tst_profile_observer_worst[i] > zox_tst_profile_observer_worst[best])) {
                best = i;
            }
        }
        if (best < 0) {
            break;
        }
        zox_log("[tst] [metric] %s observer [%s] slowest frame [%.1fms] total [%.1fms] calls [%u]", name,
            zox_observer_timings[best].name, zox_tst_profile_observer_worst[best], zox_observer_timings[best].total_ms, zox_observer_timings[best].calls);
        zox_tst_profile_observer_worst[best] = -zox_tst_profile_observer_worst[best];   // listed
    }
    // systems with no spans (no zox_sys_on_begin / end): their time is only flecs' estimate, gaps in the timeline
    for (int n = 0; n < 6; n++) {
        int best = -1;
        for (int i = 0; i < zox_tst_profile_systems_count; i++) {
            if (zox_tst_profile_systems[i].unspanned_ms > 0.5 && (best < 0 || zox_tst_profile_systems[i].unspanned_ms > zox_tst_profile_systems[best].unspanned_ms)) {
                best = i;
            }
        }
        if (best < 0) {
            break;
        }
        zox_log("[tst] [metric] %s system [%s] has no span: flecs' time [%.1fms] over [%i] frames (cpu time, all threads)", name,
            zox_get_name(zox_tst_profile_systems[best].system), zox_tst_profile_systems[best].unspanned_ms, zox_tst_profile_frame_index);
        zox_tst_profile_systems[best].unspanned_ms = -zox_tst_profile_systems[best].unspanned_ms;
    }
    int order[zox_tst_profile_max_systems];
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        order[i] = i;
    }
    qsort(order, zox_tst_profile_systems_count, sizeof(int), zox_tst_profile_compare);
    for (int i = 0; i < 12 && i < zox_tst_profile_systems_count; i++) {
        const ZoxTstProfileSystem* s = &zox_tst_profile_systems[order[i]];
        zox_log("[tst] [metric] %s system [%s]%s slowest frame [%.1fms] (frame %i) average [%.2fms]", name,
            zox_get_name(s->system), s->multi_threaded ? " (mt)" : "", s->worst_ms, s->worst_frame, s->sum_ms / fmax(1, zox_tst_profile_frame_index - 2));
    }
}

// stops streaming the raw data (export.c): its systems' names written, the files closed
void zox_profile_export_end(ecs* world) {
    if (!zox_profile_export_frames) {
        return;
    }
    char path[600];
    snprintf(path, sizeof(path), "%s/names.csv", zox_profile_export_folder);
    FILE* names = fopen(path, "w");
    if (names) {
        fprintf(names, "id,name,multi_threaded\n");
        for (int i = 0; i < zox_tst_profile_systems_count; i++) {
            fprintf(names, "%i,%s,%i\n", i, zox_get_name(zox_tst_profile_systems[i].system), zox_tst_profile_systems[i].multi_threaded);
        }
        fclose(names);
    }
    fclose(zox_profile_export_frames);
    fclose(zox_profile_export_systems);
    fclose(zox_profile_export_observers);
    zox_profile_export_frames = zox_profile_export_systems = zox_profile_export_observers = NULL;
    zox_log("[profile] written [%s]", zox_profile_export_folder);
}

// --profile, every frame
void zox_profile_update(ecs* world) {
    if (zox_profile_spikes) {
        zox_tst_profile_frame(world);
    }
}
