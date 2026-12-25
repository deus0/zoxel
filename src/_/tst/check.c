#pragma once

#define zox_tst_check(cond, ...) {\
    zox_tst_checks++;\
    if (!(cond)) {\
        zox_tst_fails++;\
        zox_loge("[tst] FAIL: " __VA_ARGS__);\
    }\
}

extern int zox_exit_code;
extern int zox_tst_checks, zox_tst_fails;
extern const char* zox_tst_waiting;
extern const char* zox_tst_name;
extern byte zox_tst_testing;
typedef byte (*zox_tst_ready_fun)(ecs* world);
typedef void (*zox_tst_check_fun)(ecs* world);
typedef void (*zox_tst_setup_fun)(void);
typedef struct zox_tst {
    const char* name;
    zox_tst_ready_fun ready;
    zox_tst_check_fun check;
    double timeout;
    zox_tst_setup_fun setup;
    zox_tst_ready_fun fixture;  // makes its scene, 1 once it's there: the app boots with no menu or game (zox_tst_set_fixture)
    byte menus;
    byte exits;
    byte game;
    byte tool;      // a capture to look at (bsh/tool.sh), not a check: run by name, in no suite
    byte manual;    // checks, but run by hand as what it covers is worked on: by name, in no suite
    byte app;
    byte full;      // an app test the full game's shards keep, though its module's own suite runs the rest
    byte perf;      // measures: its numbers (zox_tst_perf) reported by bsh/tests/perf.sh, it still runs in its suite
    byte stress;    // a big load checked (bsh/tst.sh stress): out of all and perf.sh
    byte vulkan;    // runs on vulkan too (bsh/tst.sh all --vulkan-suite), opengl's suite runs it as ever
    const char* args;   // launched with these too (zox_tst_set_args: "--window 64x64"), listed for bsh/tst.sh
    const char* sweep;  // run once per value of this launch argument, sweep_from to sweep_to (zox_tst_set_sweep)
    int sweep_from;
    int sweep_to;
    ecs_entity_t module;
    const char* file;   // the source it's added in (zox_tst_add's __FILE__): a game test's folder (zox_tst_folder)
} zox_tst;
extern ecs* zox_tst_world;
extern zox_tst* zox_tst_active;
extern const zox_tst* zox_tst_selected;

extern uint zox_tst_errors_start;
extern double zox_tst_profile_excluded;
void zox_tst_pipeline_syncs_check(ecs* world);

static inline void zox_tst_profile_exclude(double ms) {
    zox_tst_profile_excluded += ms;
}

static inline int zox_tst_recycle_low_ids(ecs* world, ecs_entity_t below, int count) {
    int freed = 0;
    for (ecs_entity_t id = 1000; id < below && freed < count; id++) {
        if (!ecs_exists(world, id)) {
            ecs_make_alive(world, id);
            ecs_delete(world, id);
            freed++;
        }
    }
    return freed;
}

static inline int zox_tst_pixel_difference(const byte* a, const byte* b) {
    return abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]);
}
