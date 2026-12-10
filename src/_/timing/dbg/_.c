#include "delta.c"
#include "count.c"

void add_system_process_counter(ecs* world, entity e) {
    zox_add(e, SystemProcessed);
    zox_add(e, SystemProcessedCache);
}

void zox_systems_timing_debug(ecs* world) {
    zox_system(
        system_processed_reset_system,
        zoxp_reset,
        [out] timing.SystemProcessed,
        [out] timing.SystemProcessedCache
    );
#ifdef zox_time_systems
    // Sets our SystemDeltaCache (at end of frame)
    zox_system_1(
        system_delta_cache_system,
        zoxp_dbg_end,
        [out] timing.SystemDelta,
        [out] timing.SystemDeltaCache
    );
#endif
}
