// tst: load_bar_progress, the loading bar follows actual near-chunk completion, incrementally and clamped
static byte zox_tst_load_bar_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_load_bar_check(ecs* world) {
    const uint old_loaded = zox_stream_end_loaded, old_near = zox_stream_end_near;
    const entity bar = zox_new();
    zox_add(bar, LoadUIBar);
    zox_setv(bar, BarLevel, 1);
    const uint steps[5][2] = { { 0, 100 }, { 1, 100 }, { 50, 100 }, { 100, 100 }, { 200, 100 } };
    const float expected[5] = { 0, 0.01f, 0.5f, 1, 1 };
    for (int i = 0; i < 5; i++) {
        zox_stream_end_loaded = steps[i][0];
        zox_stream_end_near = steps[i][1];
        zox_run(world, zox_id(load_ui_bar_system));
        zox_tst_check(fabsf(zox_getv(bar, BarLevel) - expected[i]) < 0.0001f,
            "loaded [%u/%u] gave bar [%.3f], expected [%.2f]", steps[i][0], steps[i][1], zox_getv(bar, BarLevel), expected[i]);
    }
    zox_stream_end_loaded = old_loaded;
    zox_stream_end_near = old_near;
    zox_delete(bar);
}

void zox_tsts_load_bar(ecs* world) {
    (void) world;
    zox_tst_add("load_bar_progress", zox_tst_load_bar_ready, zox_tst_load_bar_check, 30);
    zox_tst_set_setup("load_bar_progress", NULL, 1);
}
