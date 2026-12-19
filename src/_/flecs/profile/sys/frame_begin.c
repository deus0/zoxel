// the frame's start, for the profiler, main thread in the first op (no merge of its own)
void zox_profile_frame_begin_system(iter* it) {
    zox_sys_on_begin();
    (void) it;
    zox_tst_profile_frame_start = get_time_ms();
    zox_sys_on_end();
} zoxd_system(zox_profile_frame_begin_system);
