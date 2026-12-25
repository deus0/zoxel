extern double zox_delta_time;
extern double zox_frame_delta;
extern double zox_current_time;
extern double zox_delta_time_system;
extern byte updating_time;
extern byte target_fps;
extern byte zox_delta_time_override_count;
extern double zox_delta_time_override;
extern double zox_time_step;
extern int frames_count, frames_per_second;

#define record_frames_ 15
#define record_frames_count 60 * record_frames_

#define init_delta_time() \
    double delta_time = zox_delta_time;

#include "stopwatch.c"
