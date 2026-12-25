#include "scene.c"
#include "bodies.c"
#include "grips.c"
#include "perf.c"

void zox_tsts_loose3(void) {
    zox_tsts_loose_bodies();
    zox_tsts_loose_grips();
    zox_tsts_perf_loose();
}
