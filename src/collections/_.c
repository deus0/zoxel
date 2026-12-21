// Concrete engine collections, and the component macros over them (arrays, queues, hashmaps).
#include "arrays/_.c"
#include "strings/_.c"
#include "hash/lock.c"
#include "macros/hashmap.c"
#include "hash/int_hashmap.c"
#include "hash/int2_hashmap.c"
#include "hash/int3_hashmap.c"
#include "hash/byte3_hashmap.c"
#include "hash/string.c"
#include "hash/component.c"

zox_hashmap(string_hashmap, entity, 0, string_data, uint, get_string_hash)

zoxel_dynamic_array(plane);
zox_hashmap(byte3_hashmap, entity, 0, byte3, uint, get_byte3_hash)
zox_hashmap(int_hashmap, entity, 0, int, uint,  get_int_hash)
zox_hashmap(int2_hashmap, entity, 0, int2, uint, get_int2_hash)
zox_hashmap(int3_hashmap, entity, 0, int3, uint, get_int3_hash)

#include "octrees/_.c"
#include "quadtrees/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_collections(ecs* world) {
    zox_module(collections);
    zox_add_module(strings);
    zox_add_module(octrees);
    zox_add_module(quadtrees);
#ifdef zox_tests
    zox_tsts_collections(world);
#endif
}
