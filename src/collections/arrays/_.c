// array component macros: fixed (zoxc_array), dynamic (zoxc_arrayd), queues (zoxc_queue) and entity lists
//  (zoxc_entities, deleting their entities with them)
uint zox_stats_arrayds_mallocs = 0;
uint zox_stats_arrayds_exists = 0;
#include "array.c"
#include "arrayd.c"
#include "queue.c"
#include "entities.c"
