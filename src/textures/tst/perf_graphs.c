// tst: perf_texture_graphs, 300 button frames (96x32) drawn by the frame graph at once: frames until all are done,
//  the time from their Generate until then, and each frame's time while they run (compare doc/stats/perf.md; the old
//  frame generator drew them in 1 frame, see doc/plans/texture_nodes.md "Performance"); drawing_per_texture: the
//  time over idle frames' (20 timed first), a texture
//  - run: bash bsh/tst.sh perf_texture_graphs --release
#define zox_tst_ptg_count 300
static entity zox_tst_ptg_textures[zox_tst_ptg_count];
static int zox_tst_ptg_frames;
static double zox_tst_ptg_begin;
static double zox_tst_ptg_last;
static double zox_tst_ptg_slowest;
static double zox_tst_ptg_idle_begin;
#define zox_tst_ptg_idle 20   // frames timed before, nothing drawn: a frame's own time
// each system's time (flecs measures them: system_times.c) at the idle start, the spawn and the end: its time drawing
//  is its time while they ran less its idle rate over those frames
#define zox_tst_ptg_systems 1024
typedef struct {
    entity system[zox_tst_ptg_systems];
    double seconds[zox_tst_ptg_systems];
    int count;
} ZoxTstPtgTimes;
static ZoxTstPtgTimes zox_tst_ptg_times[3];
static ZoxWorldTimes zox_tst_ptg_world[3];

static void zox_tst_ptg_time(ecs* world, entity system, double seconds, byte multi_threaded, void* ctx) {
    (void) world;
    (void) multi_threaded;
    ZoxTstPtgTimes* times = ctx;
    if (times->count < zox_tst_ptg_systems) {
        times->system[times->count] = system;
        times->seconds[times->count++] = seconds;
    }
}

static void zox_tst_ptg_snapshot(ecs* world, int i) {
    zox_tst_ptg_times[i].count = 0;
    zox_each_system_time(world, zox_tst_ptg_time, &zox_tst_ptg_times[i]);
    zox_tst_ptg_world[i] = zox_world_times(world);
}

static double zox_tst_ptg_seconds(int i, entity system) {
    for (int j = 0; j < zox_tst_ptg_times[i].count; j++) {
        if (zox_tst_ptg_times[i].system[j] == system) {
            return zox_tst_ptg_times[i].seconds[j];
        }
    }
    return 0;
}

byte zox_tst_perf_texture_graphs_ready(ecs* world) {
    const double now = current_time_in_seconds();
    zox_tst_ptg_frames++;
    if (zox_tst_ptg_frames == 1) {
        zox_measure_system_times(world);    // on from here: the idle frames timed too
        return 0;
    }
    if (zox_tst_ptg_frames == 2) {
        zox_tst_ptg_idle_begin = now;
        zox_tst_ptg_snapshot(world, 0);
        return 0;
    }
    if (zox_tst_ptg_frames < zox_tst_ptg_idle) {
        return 0;
    }
    if (zox_tst_ptg_frames == zox_tst_ptg_idle) {
        zox_tst_ptg_snapshot(world, 1);
        for (int i = 0; i < zox_tst_ptg_count; i++) {
            const entity e = spawn_texture(world, prefab_texture, (int2) { 96, 32 });
            zox_setv(e, FillColor, ((color) { 155, 155, 155, 144 }));
            zox_setv(e, OutlineColor, ((color) { 155, 88, 45, 200 }));
            zox_setv(e, OutlineThickness, 4);
            zox_setv(e, FrameCorner, 8);
            set_texture_graph(world, e, texture_graph_frame);
            zox_tst_ptg_textures[i] = e;
        }
        zox_tst_ptg_begin = zox_tst_ptg_last = now;
        return 0;
    }
    zox_tst_ptg_slowest = fmax(zox_tst_ptg_slowest, now - zox_tst_ptg_last);
    zox_tst_ptg_last = now;
    zox_tst_waiting = "the frames' graphs to end";
    for (int i = 0; i < zox_tst_ptg_count; i++) {
        const entity e = zox_tst_ptg_textures[i];
        if (!zox_has(e, TextureDirty) || texture_generating(world, e)) {
            return 0;
        }
    }
    return 1;
}

void zox_tst_perf_texture_graphs_check(ecs* world) {
    const double ms = (current_time_in_seconds() - zox_tst_ptg_begin) * 1000;
    const int frames = zox_tst_ptg_frames - zox_tst_ptg_idle;
    const double idle_ms = (zox_tst_ptg_begin - zox_tst_ptg_idle_begin) * 1000 / (zox_tst_ptg_idle - 2);
    zox_tst_perf("frames", frames, "frames");
    zox_tst_perf("idle_frame", idle_ms, "ms");
    zox_tst_perf("drawing_per_texture", (ms - frames * idle_ms) / zox_tst_ptg_count, "ms");
    zox_tst_perf("total", ms, "ms");
    zox_tst_perf("per_texture", ms / zox_tst_ptg_count, "ms");
    zox_tst_perf("slowest_frame", zox_tst_ptg_slowest * 1000, "ms");
    // per system: its time over its idle rate, the ones that drew (cpu time: a multi threaded one's workers summed)
    zox_tst_ptg_snapshot(world, 2);
    const double scale = (double) frames / (zox_tst_ptg_idle - 2);
    double systems_ms = 0;
    for (int i = 0; i < zox_tst_ptg_times[2].count; i++) {
        const entity system = zox_tst_ptg_times[2].system[i];
        const double idle = zox_tst_ptg_seconds(1, system) - zox_tst_ptg_seconds(0, system);
        const double extra = (zox_tst_ptg_times[2].seconds[i] - zox_tst_ptg_seconds(1, system) - idle * scale) * 1000;
        if (extra > 0.5) {     // under: noise about its idle rate
            systems_ms += extra;
            zox_log("[tst] [perf] perf_texture_graphs system [%s] [%.2f] ms", zox_get_name(system), extra);
        }
    }
    const ZoxWorldTimes* w = zox_tst_ptg_world;
    zox_tst_perf("systems", systems_ms, "ms");
    zox_tst_perf("merges", ((w[2].merge - w[1].merge) - (w[1].merge - w[0].merge) * scale) * 1000, "ms");
    zox_tst_perf("observers", ((w[2].emit - w[1].emit) - (w[1].emit - w[0].emit) * scale) * 1000, "ms");
    zox_tst_perf("commands", (double) ((w[2].adds + w[2].removes + w[2].deletes + w[2].sets) -
        (w[1].adds + w[1].removes + w[1].deletes + w[1].sets)), "commands");
    zox_tst_perf("tables", (double) (w[2].tables - w[1].tables), "tables");
    zox_tst_perf("adds", (double) (w[2].adds - w[1].adds) / zox_tst_ptg_count, "per texture");
    zox_tst_perf("removes", (double) (w[2].removes - w[1].removes) / zox_tst_ptg_count, "per texture");
    zox_tst_perf("sets", (double) (w[2].sets - w[1].sets) / zox_tst_ptg_count, "per texture");
    zox_tst_perf("deletes", (double) (w[2].deletes - w[1].deletes) / zox_tst_ptg_count, "per texture");
    zox_tst_perf("observers_ran", (double) (w[2].observers - w[1].observers) / zox_tst_ptg_count, "per texture");
    char moved[2048];   // the ids added and removed most (the run: idle frames' few too), what each step costs
    zox_count_ids_totals(world, moved, sizeof(moved), 24);
    zox_log("[tst] [perf] perf_texture_graphs moved [%s]", moved);
    for (int i = 0; i < zox_tst_ptg_count; i++) {
        zox_delete(zox_tst_ptg_textures[i]);
    }
}
