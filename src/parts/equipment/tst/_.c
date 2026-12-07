#include "slot_types.c"
#include "menu_tabs.c"
#include "clothes.c"
#include "body_views.c"
#include "body_poses.c"
#include "ik_poses.c"
#include "punch_views.c"
#include "walk_views.c"
#include "outline_views.c"

void zox_tsts_equipment(ecs* world) {
    zox_tsts_equipment_slot_types(world);
    zox_tsts_parts_tabs(world);
#ifndef zox_module_universe
    zox_tsts_clothes(world);
    zox_tsts_body_views(world);
    zox_tsts_body_poses(world);
    zox_tsts_ik_poses(world);
    zox_tsts_punch_views(world);
    zox_tsts_walk_views(world);
    zox_tsts_outline_views(world);
#endif
}
