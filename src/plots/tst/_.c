// tst: plot_lines, a plot's samples to its lines' heights (add_double_to_samples, plot_limit_system, plot_line_system)
//  - bare entities: samples (DoubleData, 4), a plot linked to them (100 high), a line per sample
//  - 4 falling samples pushed (oldest first): they shift along, the newest last
//  - its limits: the lowest sample, twice the highest (its headroom), from falling samples too
//  - each line ends at its sample's height between them: (sample - min) / (max - min) of the plot's height
#define zox_tst_plot_count 4
static entity zox_tst_plot_samples, zox_tst_plot, zox_tst_plot_lines[zox_tst_plot_count];
static int zox_tst_plot_frames;
static const double zox_tst_plot_pushed[zox_tst_plot_count] = { 400, 300, 250, 200 };
static const int zox_tst_plot_heights[zox_tst_plot_count] = { 33, 16, 8, 0 };   // of 100, between 200 and 800

static byte zox_tst_plot_lines_ready(ecs* world) {
    if (zox_tst_plot) {
        return ++zox_tst_plot_frames == 2;   // its lines run before its limits: the second frame's use them
    }
    zox_tst_plot_samples = zox_new();
    DoubleData data = (DoubleData) { 0 };
    initialize_DoubleData(&data, zox_tst_plot_count);
    memset(data.value, 0, data.length * sizeof(double));
    zox_set_ptr(zox_tst_plot_samples, DoubleData, data);
    dispose_DoubleData(&data);
    for (int i = 0; i < zox_tst_plot_count; i++) {
        add_double_to_samples(world, zox_tst_plot_samples, zox_tst_plot_pushed[i]);
    }
    zox_tst_plot = zox_new();
    zox_add(zox_tst_plot, Plot);
    zox_setv(zox_tst_plot, PlotMin, 0);
    zox_setv(zox_tst_plot, PlotMax, 0);
    zox_setv(zox_tst_plot, LayoutSize, ((int2) { 200, 100 }));
    zox_set_link(world, zox_tst_plot, PlotDataLink, zox_tst_plot_samples);
    for (int i = 0; i < zox_tst_plot_count; i++) {
        const entity line = zox_new();
        zox_add(line, PlotLine);
        zox_setv(line, PlotLineIndex, i);
        zox_set(line, LayoutLinePoints, { int2_zero, int2_zero });
        zox_set_parent(world, line, zox_tst_plot);
        zox_tst_plot_lines[i] = line;
    }
    return 0;
}

static void zox_tst_plot_lines_check(ecs* world) {
    const DoubleData* data = zox_get(zox_tst_plot_samples, DoubleData);
    for (int i = 0; i < zox_tst_plot_count; i++) {
        zox_tst_check(data->value[i] == zox_tst_plot_pushed[i], "sample [%i] is [%.0f], pushed [%.0f]",
            i, data->value[i], zox_tst_plot_pushed[i]);
    }
    const double min = zox_getv(zox_tst_plot, PlotMin), max = zox_getv(zox_tst_plot, PlotMax);
    zox_tst_check(min == 200 && max == 800, "its limits are [%.0f to %.0f], not [200 to 800] (the lowest, twice the highest)",
        min, max);
    for (int i = 0; i < zox_tst_plot_count; i++) {
        const int height = zox_get(zox_tst_plot_lines[i], LayoutLinePoints)->end.y;
        zox_tst_check(height == zox_tst_plot_heights[i], "line [%i] is [%i] high, its sample [%.0f] is [%i]",
            i, height, zox_tst_plot_pushed[i], zox_tst_plot_heights[i]);
    }
}

void zox_tsts_plots() {
    zox_tst_add("plot_lines", zox_tst_plot_lines_ready, zox_tst_plot_lines_check, 10);
    zox_tst_set_setup("plot_lines", NULL, 1);
}
