// Vectors, column-major matrices, quaternions, geometry and noise.
#define zox_maths_implementation_visible
#include "dat/constants.c"
#include "fun/_.c"
#include "bounds/_.c"
#include "planes/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_maths(ecs* world) {
    zox_module(maths);
    set_noise_seed(get_unique_time_seed());
#ifdef zox_tests
    zox_tsts_maths();
#endif
}
