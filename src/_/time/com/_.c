// each system's time and runs (dbg/, the profiler)
zoxc_double(SystemDelta);
zoxc_double(SystemDeltaCache);
zoxc_double(SystemDeltaMax);
zoxc_int(SystemProcessed);     // Counter for how many times it processed
zoxc_int(SystemProcessedCache);
zox_tag(TrackMaxSystem);

void zox_components_time(ecs* world) {
    zoxd_tag(TrackMaxSystem);
    zoxd_double(SystemDelta);
    zoxd_double(SystemDeltaCache);
    zoxd_double(SystemDeltaMax);
    zoxd_int(SystemProcessed);
    zoxd_int(SystemProcessedCache);
}
