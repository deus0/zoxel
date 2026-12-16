//! Brain-local graphs with individual neurons, compact clusters and tick-based feedback.
#include "dat/graph.c"
#include "dat/storage.c"
#include "com/_.c"
#include "ins/modulation.c"
#include "ins/memory.c"
#include "ins/brain.c"
#include "fun/modulation.c"
#include "fun/identity.c"
#include "fun/schedule.c"
#include "fun/evaluate.c"
#include "fun/reset.c"
#include "ins/learning.c"
#include "fun/decision.c"
#include "fun/learning.c"
#include "fun/edit.c"
#include "fun/growth.c"
#include "fun/share.c"
#include "fun/binary_brain.c"
#include "dbg/graph.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_neurals(ecs* world) {
    zox_module(neurals);
    zox_components_neurals(world);
#ifdef zox_tests
    zox_tsts_neurals();
#endif
}
