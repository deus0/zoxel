// tst: perf_locomotion, what walking costs a body: each system of it run by itself over a crowd
//  - 128 people of bare bones (locomotion.c), walking: the walk's timing and swing (arm_control_system), its feet planted
//    (feet_plant_system), its legs bent to them (leg_ik_system); logs the microseconds a body of each
//  - terrains' collision_feet, each planted foot's ground, isn't in it: it needs a terrain
//  - run: bash bsh/tst.sh perf_locomotion --release
#define zox_tst_pl_bodies 128
#define zox_tst_pl_runs 10
#define zox_tst_pl_frames 50
static int zox_tst_pl_frame = 0;
static entity zox_tst_pl_skeletons[zox_tst_pl_bodies];

static byte zox_tst_pl_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    for (int i = 0; i < zox_tst_pl_bodies; i++) {
        if (!zox_tst_pl_frame) {
            zox_tst_loco_spawn(world, 0);
            zox_tst_pl_skeletons[i] = zox_tst_loco[0].skeleton;
            zox_setv(zox_tst_loco[0].owner, Velocity3D, ((float3) { 0, 0, 1.3f }));
            zox_setv(zox_tst_loco[0].skeleton, WalkState, 1);
        } else if (zox_tst_pl_frame == 2) {
            bone_bodies_add(world, zox_tst_pl_skeletons[i]);
            zox_add(zox_tst_pl_skeletons[i], PlantFeet);    // (a commit before it plants near bodies' feet: the same work)
        }
    }
    return ++zox_tst_pl_frame > 60;
}

static void zox_tst_pl_time(ecs* world, const char* name, entity system) {
    zox_tst_bench bench = { 0 };
    for (int run = 0; run < zox_tst_pl_runs; run++) {
        const double begin = get_time_ms();
        for (int frame = 0; frame < zox_tst_pl_frames; frame++) {
            zox_run(world, system);
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, zox_tst_pl_bodies * zox_tst_pl_frames);
    }
    char unit[96];
    snprintf(unit, sizeof(unit), "ns a body, slowest [%.0f]", bench.slowest);
    zox_tst_perf(name, zox_tst_bench_average(&bench), unit);
}

static void zox_tst_pl_check(ecs* world) {
    zox_tst_check(zox_getv(zox_tst_loco[0].legs[0].thigh, IKWeight) > 0.9f, "its feet aren't planted [%.2f]",
        zox_getv(zox_tst_loco[0].legs[0].thigh, IKWeight));
    zox_tst_pl_time(world, "walk_swing", zox_id(arm_control_system));
    zox_tst_pl_time(world, "walk_feet", zox_id(feet_plant_system));
    zox_tst_pl_time(world, "walk_legs", zox_id(leg_ik_system));
}

void zox_tsts_perf_locomotion(void) {
    zox_tst_add("perf_locomotion", zox_tst_pl_ready, zox_tst_pl_check, 60);
    zox_tst_set_setup("perf_locomotion", NULL, 1);
    zox_tst_set_perf("perf_locomotion");
}
