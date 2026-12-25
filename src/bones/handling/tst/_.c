// Handling tests, on the balance tests' bodies (bones/tst/balance_body.c)
#include "scene.c"
#include "reach.c"
#include "hold.c"
#include "push.c"
#include "brace.c"
#include "carry.c"
#include "limbs.c"
#include "perf.c"

static void zox_tsts_handling(void) {
    zox_tsts_handling_reach();
    zox_tsts_handling_hold();
    zox_tsts_handling_push();
    zox_tsts_handling_brace();
    zox_tsts_capsule_carry();
    zox_tsts_handling_limbs();
    zox_tsts_perf_handling();
}
