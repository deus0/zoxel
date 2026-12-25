/*
 * +------------------------------------------------------+
 * | Zox Module: Zoxel Story                              |
 * |                                                      |
 * |  Its realms' quests, dialogues and achievements      |
 * |                                                      |
 * +------------------------------------------------------+
 */
#include "sys/_.c"

void import_zoxel_story(ecs* world) {
    zox_module(zoxel_story);
    zox_systems_zoxel_story(world);
}
