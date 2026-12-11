// the profiler's data: frame and system times sampled into curves (DoubleData) for plots and the debug overlays
entity frame_times_samples = 0;
entity fps_curve = 0;
entity max_systems_data = 0;
uint system_times_display_count = 20;
byte zox_log_lags = 0;
const double zox_lag_cutoff = 4;   // ms a system may take before its lag is logged (else its SystemDeltaMax)

// Adds the latest time onto system and moves rest of list up
void add_double_to_samples(ecs *world, entity e, double value) {
    if (!zox_valid(e) || !zox_has(e, DoubleData)) {
        return;
    }
    /*if (zox_has(e, PlotPaused) && zox_getv(e, PlotPaused)) {
        zox_log("plot [%lu] is paused.", e);
        return;
    }*/
    DoubleData* data = zox_getm(e, DoubleData);
    if (!data || !data->length || !data->value) {
        return;
    }
    for (int i = 0; i < data->length - 1; i++) {
        data->value[i] = data->value[i + 1];
    }
    data->value[data->length - 1] = value;
}

// the frame's time, uncapped, onto the frame samples
void frame_samples_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    add_double_to_samples(world, frame_times_samples, zox_frame_delta * 1000);
    zox_sys_on_end();
} zoxd_system(frame_samples_system);

#include "systems.c"
#include "fps_curve.c"
#include "system_time.c"
#include "max_data.c"
#include "max_system.c"
#include "delta_log.c"

void zox_systems_profiler(ecs* world) {
    frame_times_samples = zox_new();
    DoubleData data = (DoubleData) { 0 };
    initialize_DoubleData(&data, record_frames_count);
    memset(data.value, 0, data.length * sizeof(double));    // unrecorded frames are none, not malloc's garbage
    zox_set_ptr(frame_times_samples, DoubleData, data);
    dispose_DoubleData(&data);
    zox_system_1(
        frame_samples_system,
        zoxp_time,
        0
    );
    zox_system(
        fps_curve_system,
        zoxp_update,
        0
    );
    // a curve's max
    zox_system(
        max_data_system,
        zoxp_update,
        [in] plots.DoubleData,
        [out] plots.DoubleDataMax,
    );
#ifdef zox_time_systems
    add_system_log_components(world);
    fps_curve = spawn_fps_curve(world);
    // a system's SystemDeltaCache onto its curve
    zox_system_1(
        system_time_add_system,
        zoxp_dbg_begin,
        [in] core.SystemDeltaCache,
        [out] plots.DoubleData
    );
    // logs a SystemDeltaCache too high
    zox_system_1(
        system_delta_log_system,
        zoxp_dbg_begin,
        [in] core.SystemDeltaCache
    );
    // the highest DoubleDataMax of all systems
    zox_system(
        max_system_system,
        zoxp_update,
        [in] plots.DoubleDataMax,
        [none] core.ZoxSystem
    );
#endif
}
