/*
 * +------------------------------------------------------------------+
 * | Zox Module: Portal Skills                                        |
 * |                                                                  |
 * |  Portal Balls - Placement - A Caster's Two Portals               |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - a skill that shoots a ball, which opens a portal where it lands: the first blue, the second red, linked
 *      - what portals are and do is the portals module's (doc/modules/portals.md), it doesn't know of this one
 *      - doc/modules/skills.md
 *
 * */
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_portal_skills(ecs* world) {
    zox_module(portal_skills);
    zox_components_portal_skills(world);
    zox_prefabs_portal_skills(world);
    zox_systems_portal_skills(world);
#ifdef zox_tests
    zox_tsts_portal_skills(world);
#endif
}
