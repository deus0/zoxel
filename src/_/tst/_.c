#include "check.c"
// build.sh --memory (AddressSanitizer): lists memory nothing points to any more before a test's _exit (which skips the
//  sanitizer's own check at exit), i.e. a component's array not freed when its entity was deleted
#if defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
static inline void zox_tst_leak_check() {
    __lsan_do_leak_check();
}
#else
static inline void zox_tst_leak_check() { }
#endif

// Automated Tests
//  - run: bash bsh/tst.sh <name>  (or ./zoxel-dev.bin --tst <name> --autostart --background)
//  - a test registers with zox_tst_add(name, ready, check, timeout) in its module
//      ready: returns 1 once the world is in a state to check
//      check: uses zox_tst_check, failures are counted and logged
//  - the app exits once checked (exit code 0 pass, 1 fail), or fails on timeout
//  - list tests: --tst list, run all: bash bsh/tst.sh all (make tests)
//  - fails fast once [zox_tst_errors_max] errors are logged during the test (error spam)
//  - fails fast when its zox_tst_progress value doesn't change for [zox_tst_stall_seconds]
//  - logs "still waiting" every [zox_tst_heartbeat_seconds]



#define zox_tsts_max 2048   // over it, tests were dropped with only a log line (128 was full by 2026-11-13, 1024 by 2026-12-21)
zox_tst zox_tsts[zox_tsts_max];
int zox_tsts_count = 0;
ecs* zox_tst_world = NULL;
const char* zox_tst_name = NULL;   // set by --tst <name>
byte zox_tst_testing = 0;           // a test was selected before boot, unlike the transient zox_tst_name
const zox_tst* zox_tst_selected = NULL;  // registration selected before boot
zox_tst* zox_tst_active = NULL;
int zox_tst_fails = 0;
int zox_tst_checks = 0;
const char* zox_tst_waiting = ""; // set by ready functions, logged on timeout
// fail fast: errors logged since the test started, over this ends it (--tst-errors <n>)
uint zox_tst_errors_max = 100;
uint zox_tst_errors_start = 0;
// fail fast: a waiting test reports progress with zox_tst_progress, no change for this long fails it
double zox_tst_stall_seconds = 20;
// scales every test's timeout and stall time, i.e. software rendering runs slower (--tst-timescale <f>)
double zox_tst_timescale = 1;
double zox_tst_progress_value = 0;
double zox_tst_progress_time = 0;
byte zox_tst_progress_used = 0;
double zox_tst_progress_longest = 0;   // longest no progress wait, logged at the end to tune the stall
// logs what it's waiting for every few seconds, so a slow test doesn't look hung
double zox_tst_heartbeat_seconds = 5;

// what modules add to the "still waiting" line (graphics: its live gpu counts): each writes into text, returns its length
typedef int (*zox_tst_status_fun)(char* text, int size);
#define zox_tst_statuses_max 8
zox_tst_status_fun zox_tst_statuses[zox_tst_statuses_max];
int zox_tst_statuses_count = 0;

void zox_tst_add_status(zox_tst_status_fun fun) {
    if (zox_tst_statuses_count < zox_tst_statuses_max) {
        zox_tst_statuses[zox_tst_statuses_count++] = fun;
    }
}
// --tst-record <path>: the whole test recorded there, by what can draw (graphics adds its gif recorder). stop returns the
//  frames recorded, -1 if the test recorded something itself
typedef byte (*zox_tst_record_start_fun)(const char* path);
typedef int (*zox_tst_record_stop_fun)(void);
static zox_tst_record_start_fun zox_tst_record_start = NULL;
static zox_tst_record_stop_fun zox_tst_record_stop = NULL;
static char zox_tst_record_path[1024] = "";
static byte zox_tst_recording = 0;
static byte zox_tst_fixed = 0;      // its fixture's made, or it has none

void zox_tst_set_recorder(zox_tst_record_start_fun start, zox_tst_record_stop_fun stop) {
    zox_tst_record_start = start;
    zox_tst_record_stop = stop;
}

static void zox_tst_record_begin() {
    if (!zox_tst_record_path[0]) {
        return;
    }
    if (!zox_tst_record_start) {
        zox_log("[tst] nothing to record, this build has no graphics");
        return;
    }
    zox_tst_recording = zox_tst_record_start(zox_tst_record_path);
}

// NOTE: bsh/tst.sh parses "[tst] recorded"
static void zox_tst_record_end() {
    if (!zox_tst_recording) {
        return;
    }
    zox_tst_recording = 0;
    const int frames = zox_tst_record_stop();
    if (frames > 0) {
        zox_log("[tst] recorded [%i] frames", frames);
    } else if (frames < 0) {
        zox_log("[tst] nothing recorded, the test makes its own recordings (its folder in tst/)");
    } else {
        zox_log("[tst] nothing to record, the test drew no frames");
    }
}

double zox_tst_started_time = 0;
double zox_tst_heartbeat_time = 0;

// the harness' own clock, the wall's: a hang's found whatever a test's clock does (zox_tst_step)
static inline double zox_tst_now() {
    static double begin = 0;
    begin = begin ? begin : current_time_in_seconds() - zox_current_time;
    return current_time_in_seconds() - begin;
}

// a test's clock: every frame's this long (1.0 / 60), and they run as fast as they can. A test that waits two seconds of
//  the game waits 120 frames, the same on any machine
static inline void zox_tst_step(double seconds) {
    zox_time_step = seconds;
}

// called by ready functions with any number that changes while things progress (counts, states)
void zox_tst_progress(double value) {
    if (!zox_tst_progress_used || value != zox_tst_progress_value) {
        if (zox_tst_progress_used && zox_tst_now() - zox_tst_progress_time > zox_tst_progress_longest) {
            zox_tst_progress_longest = zox_tst_now() - zox_tst_progress_time;
        }
        zox_tst_progress_used = 1;
        zox_tst_progress_value = value;
        zox_tst_progress_time = zox_tst_now();
    }
}

// Logs and counts a failure when cond is false

// adds a test, from the source it's in (its outputs' folder, zox_tst_folder)
#define zox_tst_add(...) zox_tst_add_from(__FILE__, __VA_ARGS__)
void zox_tst_add_from(
    const char* file,
    const char* name,
    byte (*ready)(ecs* world),
    void (*check)(ecs* world),
    double timeout)
{
    if (zox_tsts_count >= zox_tsts_max) {
        zox_loge("[tst] too many tests, raise zox_tsts_max");
        return;
    }
    // named fields: a field added to zox_tst shifted the module into full (every module suite found no tests)
    zox_tsts[zox_tsts_count] = (zox_tst) { .name = name, .ready = ready, .check = check, .timeout = timeout,
        .module = zox_tst_world ? ecs_get_scope(zox_tst_world) : 0, .file = file };
    zox_tsts_count++;
}

// the folder of a test's outputs under tst/: a game test's in gam/<game>/tst/<folder>/ that folder (models, maps), else
//  its module's name (models, npcs); tst/<folder>/<test>/ (zox_tst_path)
const char* zox_tst_folder(const zox_tst* t) {
    static char folder[64];
    const char* tst = t->file && strstr(t->file, "gam/") ? strstr(t->file, "/tst/") : NULL;
    const char* end = tst ? strchr(tst + 5, '/') : NULL;
    if (end && end - (tst + 5) < (int) sizeof(folder)) {
        snprintf(folder, sizeof(folder), "%.*s", (int) (end - (tst + 5)), tst + 5);
        return folder;
    }
    const char* module = t->module && zox_tst_world ? ecs_get_name(zox_tst_world, t->module) : NULL;
    return module ? module : "other";
}

// Makes a test a game test: it plays as a player would (input, a whole game), slow and broad, so it's listed apart
//  ("[tst] game: <name>") and run by bsh/game_tests/run.sh, not tst.sh all; the logic under it gets its own tests
void zox_tst_set_game(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].game = 1;
            zox_tsts[i].app = 1;
            return;
        }
    }
    zox_loge("[tst] can't make a game test, no test [%s]", name);
}

// Makes a test a tool: a capture or recording to look at (bsh/tools/), not a check, so it's listed apart
//  ("[tst] tool: <name>") and only run by name, in no suite
void zox_tst_set_tool(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].tool = 1;
            return;
        }
    }
    zox_loge("[tst] can't make a tool, no test [%s]", name);
}

// Makes a test a manual test: it passes or fails, but it's long or broad and run by hand while working on what it covers
//  (bash bsh/tst.sh <name>), listed apart ("[tst] manual: <name>"), in no suite
void zox_tst_set_manual(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].manual = 1;
            return;
        }
    }
    zox_loge("[tst] can't make a manual test, no test [%s]", name);
}

// Makes a test a perf test: it measures, logging its numbers with zox_tst_perf; listed ("[tst] perf: <name>") for
//  bsh/tests/perf.sh, which runs them all and reports each number against its last (doc/stats/perf.md); kept out of a
//  full run (bsh/tst.sh all): timings are flaky on shared servers
void zox_tst_set_perf(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].perf = 1;
            return;
        }
    }
    zox_loge("[tst] can't make a perf test, no test [%s]", name);
}

// Makes a test a stress test: a big load (many chunks, block voxes, edits) checked for correctness under it (nothing
//  lost, no dangling links, a frame budget kept), its numbers logged; listed ("[tst] stress: <name>"), out of a full run
//  and perf.sh: bash bsh/tst.sh stress runs them, each alone
void zox_tst_set_stress(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].stress = 1;
            return;
        }
    }
    zox_loge("[tst] can't make a stress test, no test [%s]", name);
}

// Makes a test run on both backends: opengl's suite keeps it, and it's listed ("[tst] vulkan: <name>") for the
//  vulkan build's suite (bash bsh/tst.sh all --vulkan-suite): gpu paths that differ per backend (restore, readbacks)
void zox_tst_set_vulkan(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].vulkan = 1;
            return;
        }
    }
    zox_loge("[tst] can't make a vulkan test, no test [%s]", name);
}

// Launches a test with these arguments too, the app's own (bsh/tst.sh reads them from its list, "[tst] args: <name>
//  <args>"): "--window 64x64" for a test that draws little, a small window renders fast on a software gpu
void zox_tst_set_args(const char* name, const char* args) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].args = args;
            return;
        }
    }
    zox_loge("[tst] can't give args, no test [%s]", name);
}

// Runs a test once per value of a launch argument, from to to, each its own process, passing only if every run does
//  (bsh/tst.sh reads "[tst] sweep: <name> <arg> <from> <to>"): a setting the test holds for all its values (Block Res,
//  "--block-res"), one test, not a copy a value
void zox_tst_set_sweep(const char* name, const char* arg, int from, int to) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].sweep = arg;
            zox_tsts[i].sweep_from = from;
            zox_tsts[i].sweep_to = to;
            return;
        }
    }
    zox_loge("[tst] can't sweep, no test [%s]", name);
}

// A perf test's number for the report (bsh/tests/perf.sh), lower is better: "[tst] [perf] <test> <what> [<value>] <unit>"
void zox_tst_perf(const char* what, double value, const char* unit) {
    zox_log("[tst] [perf] %s %s [%.3f] %s", zox_tst_active ? zox_tst_active->name : "none", what, value, unit);
}

// Gives a test a setup if it has none of its own: a module build's fixture, for tests a full app boots for
void zox_tst_set_setup_default(const char* name, void (*setup)(void)) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            if (!zox_tsts[i].setup) {
                zox_tsts[i].setup = setup;
                zox_tsts[i].menus = 1;
            }
            return;
        }
    }
    zox_loge("[tst] can't set a default setup, no test [%s]", name);
}

// Makes a test a full app test: it needs what only the game boots (its menus, its screen), so the full app's shards
//  keep it once its module is opted in (bsh/tst.sh verified_modules), where its module's other app tests leave them;
//  register it under #ifndef zox_module_universe
void zox_tst_set_full(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].app = 1;
            zox_tsts[i].full = 1;
            return;
        }
    }
    zox_loge("[tst] can't mark a full app test, no test [%s]", name);
}

void zox_tst_set_app(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].app = 1;
            return;
        }
    }
    zox_loge("[tst] can't mark an app test, no test [%s]", name);
}

// Adds a setup step (before boot) to a test, and whether it runs through the menus
void zox_tst_set_setup(
    const char* name,
    void (*setup)(void),
    byte menus)
{
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].setup = setup;
            zox_tsts[i].menus = menus;
            return;
        }
    }
    zox_loge("[tst] can't set setup, no test [%s]", name);
}

// Gives a test a fixture: called each frame till it returns 1, its scene made, then the test's ready is. The app boots with
//  no menu or game (huds/fun/game_ui.c), and a recording starts at the scene
void zox_tst_set_fixture(const char* name, byte (*fixture)(ecs* world)) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].fixture = fixture;
            return;
        }
    }
    zox_loge("[tst] can't give a fixture, no test [%s]", name);
}

// the test passes when the app closes itself, its ready function triggers the close
//  - main calls zox_tst_main_ended after the main loop, then returns normally, so a crash
//      or hang while closing fails it (exit code, or bsh/tst.sh's timeout)
void zox_tst_set_exits(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].exits = 1;
            return;
        }
    }
    zox_loge("[tst] can't set exits, no test [%s]", name);
}

void zox_tst_end(const char* reason) {
    zox_tst_record_end();
    if (zox_tst_progress_used) {
        zox_log("[tst] longest wait without progress [%.1fs] of [%.0fs] allowed",
            zox_tst_progress_longest,
            zox_tst_stall_seconds);
    }
    if (zox_tst_fails) {
        zox_loge("[tst] [%s] FAILED [%i/%i] %s (errors logged [%u])",
            zox_tst_active->name,
            zox_tst_fails,
            zox_tst_checks,
            reason,
            zox_log_errors_count - zox_tst_errors_start);
        zox_exit_code = 1;
    } else {
        zox_log("[tst] [%s] PASSED [%i] checks",
            zox_tst_active->name,
            zox_tst_checks);
    }
    zox_tst_active = NULL;
    if (zox_tst_world) {
        zox_profile_end(zox_tst_world);     // --profile: the last phase's report, _exit skips the engine's
    }
    // exit now, the result is logged, and app teardown has its own (unrelated) crashes
    fflush(stdout);
    fflush(stderr);
    zox_tst_leak_check();
    zox_sample_write(); // ZOX_SAMPLE, _exit skips atexit
    _exit(zox_exit_code);
}

void zox_tst_start();

// called by main once the main loop has ended
void zox_tst_main_ended() {
    if (!zox_tst_active) {
        return;
    }
    zox_tst_record_end();
    if (!zox_tst_active->exits) {
        zox_loge("[tst] [%s] FAILED, the app closed before the test finished", zox_tst_active->name);
        zox_exit_code = 1;
    } else if (zox_tst_fails) {
        zox_loge("[tst] [%s] FAILED [%i/%i] before closing", zox_tst_active->name, zox_tst_fails, zox_tst_checks);
        zox_exit_code = 1;
    } else {
        zox_log("[tst] [%s] PASSED [%i] checks, the main loop ended, closing", zox_tst_active->name, zox_tst_checks);
    }
    fflush(stdout);
    fflush(stderr);
}

void zox_tst_update(ecs* world) {
    if (zox_tst_name) {
        zox_tst_start();
        zox_tst_name = NULL;
    }
    if (!zox_tst_active) {
        return;
    }
    // NOTE: zox_log_errors_count isn't atomic, it's a spam detector, not an exact count
    const uint errors = zox_log_errors_count - zox_tst_errors_start;
    if (errors > zox_tst_errors_max) {
        zox_tst_fails++;
        zox_tst_end("too many errors logged, failing fast (raise with --tst-errors <n>)");
        return;
    }
    if (!zox_tst_fixed && zox_tst_active->fixture(world)) {
        zox_tst_fixed = 1;
        zox_tst_record_begin();     // its scene, not its loading
        return;
    }
    if (zox_tst_fixed && zox_tst_active->ready(world) && !zox_tst_active->exits) {
        if (zox_tst_active->check) {    // a tool can have none: nothing to check
            zox_tst_active->check(world);
        }
        zox_tst_end("");
        return;
    }
    if (zox_tst_progress_used && zox_tst_now() - zox_tst_progress_time > zox_tst_stall_seconds * zox_tst_timescale) {
        zox_tst_fails++;
        zox_loge("[tst] stalled, no progress for [%.0fs] waiting for: %s", zox_tst_stall_seconds * zox_tst_timescale, zox_tst_waiting);
        zox_tst_end("stalled, failing fast");
        return;
    }
    if (zox_tst_now() - zox_tst_heartbeat_time > zox_tst_heartbeat_seconds) {
        zox_tst_heartbeat_time = zox_tst_now();
        char status[256] = "";
        int length = 0;
        for (int i = 0; i < zox_tst_statuses_count && length < (int) sizeof(status) - 4; i++) {
            length += snprintf(status + length, sizeof(status) - length, i ? ", " : " (");
            length += zox_tst_statuses[i](status + length, sizeof(status) - length);
        }
        if (length) snprintf(status + length, sizeof(status) - length, ")");
        zox_log("[tst] still waiting [%.0fs] for: %s%s", zox_tst_now() - zox_tst_started_time, zox_tst_waiting, status);
    }
    if (zox_tst_now() > zox_tst_active->timeout * zox_tst_timescale * (zox_tst_record_path[0] ? 5 : 1)) {    // a recording's frames take time
        zox_tst_fails++;
        zox_loge("[tst] timed out waiting for: %s", zox_tst_waiting);
        zox_tst_end("timed out before ready");
    }
}

// Runs on the first frame, after all modules have added their tests (the list alone before it, zox_tst_setup_selected)
void zox_tst_start() {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, zox_tst_name) == 0) {
            zox_tst_active = &zox_tsts[i];
            zox_tst_errors_start = zox_log_errors_count;
            zox_tst_started_time = zox_tst_now();
            zox_tst_heartbeat_time = zox_tst_now();
            zox_log("[tst] running [%s], timeout [%.0fs]",
                zox_tst_active->name,
                zox_tst_active->timeout * zox_tst_timescale);
            if (!zox_tst_active->fixture) {
                zox_tst_fixed = 1;
                zox_tst_record_begin();
            }
            return;
        }
    }
    if (strcmp(zox_tst_name, "list") != 0) {
        zox_loge("[tst] unknown test [%s]", zox_tst_name);
        zox_exit_code = 1;
    }
    // NOTE: bsh/tst.sh parses "[tst] test: <name>" and "[tst] folder: <name> <folder>" (its logs beside its outputs),
    //  bsh/game_tests/run.sh "[tst] game: <name>" (a tool's and a manual test's in neither)
    for (int i = 0; i < zox_tsts_count; i++) {
        const char* kind = zox_tsts[i].tool ? "tool" : zox_tsts[i].manual ? "manual" : zox_tsts[i].game ? "game" : "test";
        zox_log("[tst] %s: %s", kind, zox_tsts[i].name);
        if (zox_tsts[i].perf) {
            zox_log("[tst] perf: %s", zox_tsts[i].name);
        }
        if (zox_tsts[i].stress) {
            zox_log("[tst] stress: %s", zox_tsts[i].name);
        }
        if (zox_tsts[i].vulkan) {
            zox_log("[tst] vulkan: %s", zox_tsts[i].name);
        }
        if (zox_tsts[i].args) {
            zox_log("[tst] args: %s %s", zox_tsts[i].name, zox_tsts[i].args);
        }
        if (zox_tsts[i].sweep) {
            zox_log("[tst] sweep: %s %s %i %i", zox_tsts[i].name, zox_tsts[i].sweep, zox_tsts[i].sweep_from, zox_tsts[i].sweep_to);
        }
        zox_log("[tst] folder: %s %s", zox_tsts[i].name, zox_tst_folder(&zox_tsts[i]));
        // a manual test's says how it runs after that, so its module can run it by name
        zox_log("[tst] module-test: %s %s %s%s", zox_tsts[i].module ? ecs_get_name(zox_tst_world, zox_tsts[i].module) : "",
            zox_tsts[i].name, zox_tsts[i].tool ? "tool" : zox_tsts[i].manual ? "manual" : zox_tsts[i].game ? "game" : zox_tsts[i].full ? "full" :
            zox_tsts[i].app ? "app" : "headless", !zox_tsts[i].manual ? "" : zox_tsts[i].app ? " app" : " headless");
    }
    fflush(stdout);
    zox_sample_write(); // ZOX_SAMPLE, _exit skips atexit
    _exit(zox_exit_code);
}

// Runs the active test and the frame profiler, at the end of each frame
//  - immediate: a test's checks see their changes straight away
//  - disabled unless --tst or --profile, so games have no merge for it

void zox_tst_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    const double begin = get_time_ms();
    zox_profile_update(world);     // first: the frame is the phase's it ran in, before a test moves to the next
    const double tested = get_time_ms();
    zox_tst_update(world);
    // in the next frame's time, reported apart
    zox_profile_self_ms = tested - begin;
    zox_profile_test_ms = get_time_ms() - tested;
    zox_sys_on_end();
} zoxd_system(zox_tst_system);

static byte zox_profile_ids = 0;    // --profile-ids: count what is added and removed (zox_tst_setup_selected)

void process_arguments_tst(ecs* world, char* args[], int count) {
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--profile-ms") == 0 && i + 1 < count) {
            zox_profile_spike_ms = atof(args[i + 1]);
        }
        if (strcmp(args[i], "--profile-ids") == 0) {
            zox_profile_ids = 1;
        }
        if (strcmp(args[i], "--profile") == 0) {
            zox_profile_spikes = 1;
            zox_log("+ profiling, frames over [%.0fms] are logged with their slowest systems", zox_profile_spike_ms);
        }
    }
    for (int i = 1; i < count - 1; i++) {
        if (strcmp(args[i], "--tst") == 0) {
            zox_tst_name = args[i + 1];
            zox_tst_testing = 1;
            zox_tst_selected = NULL;
            // tests are registered by now (module imports); its setup runs once every argument is read
            //  (zox_tst_setup_selected), so it sees --background and the rest, still before boot
            for (int j = 0; j < zox_tsts_count; j++) {
                if (strcmp(zox_tsts[j].name, zox_tst_name) == 0) {
                    zox_tst_selected = &zox_tsts[j];
                }
            }
            // every log line is flushed (so a crash doesn't lose the end of the log) from main's first line, --tst
        } else if (strcmp(args[i], "--tst-errors") == 0 && i + 1 < count) {
            zox_tst_errors_max = (uint) atoi(args[i + 1]);
        } else if (strcmp(args[i], "--tst-timescale") == 0 && i + 1 < count) {
            zox_tst_timescale = atof(args[i + 1]);
        } else if (strcmp(args[i], "--tst-record") == 0 && i + 1 < count) {
            snprintf(zox_tst_record_path, sizeof(zox_tst_record_path), "%s", args[i + 1]);
        }
    }
    if (zox_tst_name || zox_profile_spikes) {
        zox_set_enabled(zox_tst_system, 1);
        zox_set_enabled(zox_profile_frame_begin_system, 1);
    }
}

// after the launch arguments (main and module_main), before boot: --profile-ids' observers, the selected test's setup
//  - not as the arguments are read: that is in an observer, and flecs crashed as observers were made inside one
void zox_tst_setup_selected() {
    if (zox_profile_ids) {
        zox_count_ids_begin(zox_tst_world);
    }
    if (zox_tst_name && !zox_tst_selected) {
        zox_tst_start();    // the list (or no such test), and out: before any frame, a rendered build has no gpu yet
    }
    static byte done;
    if (done || !zox_tst_selected || !zox_tst_selected->setup) {
        return;
    }
    done = 1;
    zox_tst_selected->setup();
}

static void process_launch_tst(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "core"), argv)) {
            process_arguments_tst(world, argv, 3);
        }
    }
}

#include "launch_args.c"

// module tests below core (the "_" module), registered here as they can't see the harness
#ifdef zox_tests
#include "../flecs/tst/_.c"
#include "identity.c"
#include "persistent_names.c"
#include "arg_numbers.c"
#include "generate.c"
#endif


static byte zox_tst_exit_engine_ready(ecs* world) {
    zox_tst_check(world != NULL, "the engine world is invalid");
    engine_end();
    return 0;
}

void initialize_tst_args(ecs* world) {
    zox_tsts_launch_args(world);
    static const char* launch_args[] = { "--profile-ms", "--profile-ids", "--profile", "--tst", "--tst-errors", "--tst-timescale", "--tst-record" };
    spawn_launch_args(world, zox_lookup(world, "core"), launch_args, sizeof(launch_args) / sizeof(*launch_args));
    zox_on_add(process_launch_tst, [none] args.ArgInvoke);
}

void initialize_tst(ecs* world) {
    zox_tst_world = world;
#ifdef zox_tests
    zox_tst_add("exit_engine", zox_tst_exit_engine_ready, NULL, 30);
    zox_tst_add("persistent_identity", zox_tst_identity_ready, zox_tst_identity_check, 30);
    zox_tst_add("persistent_names", zox_tst_persistent_names_ready, zox_tst_persistent_names_check, 30);
    zox_tst_add("arg_numbers", zox_tst_arg_numbers_ready, zox_tst_arg_numbers_check, 10);
    zox_tst_add("persistent_identity_scaling", zox_tst_identity_ready, zox_tst_identity_scaling, 30);
    zox_tst_add("generate_uncounted", zox_tst_generate_uncounted_ready, zox_tst_generate_uncounted_check, 30);
    zox_tst_set_exits("exit_engine");
#endif
    zox_system_immediate(
        zox_tst_system,
        zoxp_dbg_end,
        0
    );
    zox_system_1(
        zox_profile_frame_begin_system,
        zoxp_dbg_begin,
        0
    );
    zox_set_enabled(zox_tst_system, 0);
    zox_set_enabled(zox_profile_frame_begin_system, 0);
    zox_system_times_ignore = ecs_id(zox_tst_system);
}
