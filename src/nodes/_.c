/*
 * +----------------------------------------------------------+
 * | Zox Module: Nodes                                        |
 * |                                                          |
 * |  Graphs - Links - Trees - Connections - Node State       |
 * |                                                          |
 * +----------------------------------------------------------+
 *
 *  Used By:
 *
 *      - Quests
 *      - Models
 *      - Neurals
 *
 */
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "tool/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_nodes(ecs* world) {
    zox_module(nodes);
    zox_components_nodes(world);
    zox_systems_nodes(world);
    zox_events_nodes(world);
    spawn_prefabs_nodes(world);
    add_node_kind("repeat", spawn_node_repeat_default);    // the graph editor's create menu
#ifdef zox_tests
    zox_tsts_nodes(world);
#endif
}
