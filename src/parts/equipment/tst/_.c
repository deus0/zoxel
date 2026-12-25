#include "slot_types.c"
#include "menu_tabs.c"
#include "clothes.c"
#include "body_views.c"
#include "body_poses.c"
#include "hand_poses.c"
#include "arm_length.c"
#include "ik_poses.c"
#include "punch_views.c"
#include "walk_views.c"
#include "handling_views.c"
#include "outline_views.c"
#include "gear_stats.c"
#include "gear_slots.c"
#include "spare_clothes.c"

void zox_tsts_equipment(ecs* world) {
    zox_tsts_equipment_slot_types(world);
    zox_tsts_parts_tabs(world);
    zox_tsts_gear_stats(world);
    zox_tsts_gear_slots(world);
    zox_tsts_spare_clothes(world);
#ifndef zox_module_universe
    zox_tsts_body_views(world);
    zox_tsts_body_poses(world);
    zox_tsts_hand_poses(world);
    zox_tsts_arm_length(world);
    zox_tsts_ik_poses(world);
    zox_tsts_punch_views(world);
    zox_tsts_walk_views(world);
    zox_tsts_handling_views(world);
    zox_tsts_outline_views(world);
#endif
}
