#include "grid2.c"
#include "grid3.c"
#include "capsule_maths.c"
#include "perf_spheres.c"

void zox_tsts_colliders(void) {
    zox_tsts_grid2();
    zox_tsts_grid3();
    zox_tsts_capsule_maths();
    zox_tsts_perf_spheres();
}
