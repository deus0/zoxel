// tst: perf_handling, what handling costs a body a frame (bones/handling)
//  - 64 people of bare bones: their hands empty, then each holding a box; each of its two systems by itself, and the loose
//    bodies' (physics3/loose3) with all of them held
//  - run: bash bsh/tst.sh perf_handling --release
#define zox_tst_ph_bodies 64
#define zox_tst_ph_runs 40

static byte zox_tst_ph_ready(ecs* world) {
    int kinds[zox_tst_ph_bodies] = { 0 };
    zox_tst_balance_begin(world, kinds, zox_tst_ph_bodies, zox_tst_handle_dt);
    return 1;
}

static void zox_tst_ph_time(ecs* world, const char* name, entity system) {
    zox_tst_bench bench = { 0 };
    for (int run = 0; run < zox_tst_ph_runs; run++) {
        zox_tst_balance_run(world, zox_tst_ph_bodies, zox_tst_handle_dt);
        const double delta = zox_delta_time;
        zox_delta_time = zox_tst_handle_dt;
        const double begin = get_time_ms();
        zox_run(world, system);
        zox_tst_bench_add(&bench, get_time_ms() - begin, zox_tst_ph_bodies);
        zox_delta_time = delta;
    }
    char unit[96];
    snprintf(unit, sizeof(unit), "ns a body, slowest [%.0f]", bench.slowest);
    zox_tst_perf(name, zox_tst_bench_average(&bench), unit);
}

static void zox_tst_ph_check(ecs* world) {
    zox_tst_ph_time(world, "handling_empty", zox_id(handling_system));
    zox_tst_ph_time(world, "handling_hands_empty", zox_id(handling_hands_system));
    for (int i = 0; i < zox_tst_ph_bodies; i++) {
        zox_tst_balance_boxes[i] = zox_tst_loose_box(world, (float3) { i * 4.0f, 0.1f, 0.28f }, float3_single(0.1f), 2);
        body_hold(world, zox_tst_balance[i].body.owner, zox_tst_balance_boxes[i]);
    }
    zox_tst_balance_box_count = zox_tst_ph_bodies;
    for (int f = 0; f < 90; f++) {
        zox_tst_balance_run(world, zox_tst_ph_bodies, zox_tst_handle_dt);
    }
    zox_tst_check(body_holds(world, zox_tst_balance[0].body.owner, zox_tst_balance_boxes[0]), "they don't hold them");
    zox_tst_ph_time(world, "handling_held", zox_id(handling_system));
    zox_tst_ph_time(world, "handling_hands_held", zox_id(handling_hands_system));
    zox_tst_ph_time(world, "handling_loose_held", zox_id(loose3_system));
    for (int i = 0; i < zox_tst_ph_bodies; i++) {
        zox_delete(zox_tst_balance_boxes[i]);
    }
    zox_tst_balance_box_count = 0;
    zox_tst_balance_end(world, zox_tst_ph_bodies);
}

static void zox_tsts_perf_handling(void) {
    zox_tst_add("perf_handling", zox_tst_ph_ready, zox_tst_ph_check, 10);
    zox_tst_set_setup("perf_handling", NULL, 1);
    zox_tst_set_perf("perf_handling");
}
