// Profile: what times the frame, core's, after flecs: its phases wrap flecs' (doc/howto/profiling.md)
//  - mcr/spans.c: each system's span (zox_sys_on_begin), so before any system
//  - mcr/parts.c: named parts of a system's work (zox_profile_part)
//  - dat/phases.c: its phases, wrapped round the pipeline's
//  - fun/system_times.c: flecs' own times (systems, merges, observers, tables)
//  - fun/gpu_wait.c: the cpu's waits on the gpu, by where
//  - fun/export.c: its raw data, every frame and system, streamed to a folder (bsh/tools/profile_summary.sh)
//  - fun/report.c: --profile's frames, phases and their reports
//  - sys/frame_begin.c: the frame's start (tests and --profile turn it on)
#include "mcr/spans.c"
#include "mcr/parts.c"
#include "dat/phases.c"
#include "fun/system_times.c"
#include "fun/gpu_wait.c"
#include "fun/export.c"
#include "fun/report.c"
#include "sys/frame_begin.c"

// its phases, before any system is put in them (core's import, first)
void initialize_zox_profile(ecs* world) {
    initialize_zox_profile_phases(world);
}
