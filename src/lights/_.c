// TODO: Refactor chunk3 lights here
#define zox_generate_lights_sunlight 1
#define zox_refresh_lights 1
byte zox_smooth_lighting = 1;
#include "com/_.c"
#include "lights3/_.c"
#include "eve/_.c"

// --noemitters: glow stones and lamps don't light, to measure what their light costs (doc/features/day_night.md)
void process_arguments_lights(ecs *world, char* args[], int count) {
    (void) world;
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--noemitters") == 0) {
            zox_no_emitters = 1;
        } else if (strcmp(args[i], "--nolights") == 0) {
            zox_lighting = 0;
            zox_settings_set_by_args("Lighting");
        }
    }
}
#ifdef zox_tests
#include "tst/_.c"
#endif

static void process_launch_lights(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "lights"), argv)) {
            process_arguments_lights(world, argv, 3);
        }
    }
}

void import_lights(ecs* world) {
    zox_module(lights);
    zox_launch_help("Graphics",
        "        --noemitters        glow stones and lamps don't light (measuring their light's cost)\n"
        "        --nolights          unlit geometry (tests: inspect shapes without lighting)\n");
    zox_events_lights(world);
    static const char* launch_args[] = { "--noemitters", "--nolights" };
    spawn_launch_args(world, zox_lookup(world, "lights"), launch_args, 2);
    zox_on_add(process_launch_lights, [none] args.ArgInvoke);
    zoxd_components_lights(world);
    zox_add_module(lights3);
#ifdef zox_tests
    zox_tsts_chunks3_sides();
    zox_tsts_lights();
    zox_tsts_lights_gpu(world);
    zox_tsts_lights_gpu_neighbours(world);
    zox_tsts_lights_gpu_stress(world);
    zox_tsts_chunk_cull();
#endif
}
