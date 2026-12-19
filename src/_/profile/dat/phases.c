// The profiler's phases, wrapped round the pipeline's from here (dat/pipelines.c doesn't know them): the frame's first
//  and last, for what measures or watches a whole frame (the profiler's frame start, tests, debug tools)
entity zoxp_dbg_begin;          // debug, the frame's start
entity zoxp_dbg_end;            // debug, the frame's end

void initialize_zox_profile_phases(ecs* world) {
#ifdef flecs_profiler
    zox_phase_after(zoxp_dbg_begin, EcsOnStore);    // in flecs' own phases, for its profiler
#else
    zoxp_dbg_begin = zox_phase(world, "zoxp_dbg_begin");
#endif
    zox_phase_depend(world, zoxp_begin, zoxp_dbg_begin);
    zox_phase_after(zoxp_dbg_end, zoxp_writable);
}
