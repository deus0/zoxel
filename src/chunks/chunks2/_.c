// Sparse tile storage and spatial queries for a 2D chunk hierarchy.

#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "eve/_.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_chunks2(ecs* world) {
    zox_module(chunks2);
    zox_components_chunks2(world);
    spawn_prefabs_chunks2(world);
    zox_observer(chunk2_position_event, EcsOnSet, [in] chunks2.Chunk2Position, [none] chunks2.Chunk2);
#ifdef zox_tests
    zox_tsts_chunks2();
#endif
}
