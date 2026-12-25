double time_begin = 0;
double zox_current_time = 0;
double zox_delta_time = 0;
double zox_frame_delta = 0;     // the frame's delta before max_zox_delta_time caps it (profiler graphs)
byte zox_delta_time_override_count = 0;
double zox_delta_time_override = 0;
double zox_time_step = 0;           // over 0, every frame is this long whatever it took: a test's clock (zox_tst_step)
double frames_per_second_time = 0.0;
int frames_count, frames_per_second = 0;
double zox_current_time_check = 0.0;
const double max_zox_delta_time = 1.0 / 10.0;
byte last_updated_time = 0;
byte updating_time = 1;

