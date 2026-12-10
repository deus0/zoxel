/*
 * +------------------------------------------------------+
 * | Zox Module: Dungeons                                 |
 * |                                                      |
 * |  Rooms - Layouts - Encounters - Traps - Growth       |
 * |                                                      |
 * +------------------------------------------------------+
 */
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void zox_prefabs_dungeons(ecs* world) {
    prefab_dungeon = spawn_prefab_dungeon(world);
}

void import_dungeons(ecs* world) {
    zox_module(dungeons);
    zox_components_dungeons(world);
    zox_systems_dungeons(world);
    zox_prefabs_dungeons(world);
#ifdef zox_tests
    zox_tsts_dungeons();
#endif
}
