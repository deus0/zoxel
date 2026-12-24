/*
 * +------------------------------------------------------+
 * | Zox Module: Dungeons                                 |
 * |                                                      |
 * |  Layouts - Rooms - Corridors - Chunk Carving         |
 * |                                                      |
 * |  Uses: Regions - Tunks - Chunks - Heights - Blocks   |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  A region places its dungeons (sys/spawn.c), each a zone; a dungeon's layout is a graph of rooms and corridors
 *  from its seed (fun/layout.c), spawned as its children; chunks carve the boxes reaching them as they generate
 *  (sys/chunks.c, fun/geometry.c). doc/modules/dungeons.md
 */
#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void zox_prefabs_dungeons(ecs* world) {
    prefab_dungeon = spawn_prefab_dungeon(world);
    prefab_dungeon_room = spawn_prefab_dungeon_box(world, "prefab_dungeon_room");
    zox_add(prefab_dungeon_room, DungeonRoom);
    prefab_dungeon_corridor = spawn_prefab_dungeon_box(world, "prefab_dungeon_corridor");
    zox_add(prefab_dungeon_corridor, DungeonCorridor);
    prefab_dungeon_chest = spawn_prefab_dungeon_chest(world);
}

void import_dungeons(ecs* world) {
    zox_module(dungeons);
    zox_components_dungeons(world);
    zox_systems_dungeons(world);
    zox_events_dungeons(world);
    zox_styles_dungeons(world);
    zox_prefabs_dungeons(world);
    zox_debug_dungeons(world);
#ifdef zox_tests
    zox_tsts_dungeons();
#endif
}
