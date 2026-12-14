#include "gizmo_owner.c"
#include "data_ui.c"
#include "held_fixture.c"
#include "placement_box.c"
#include "placement_preview.c"
#include "give.c"

void zox_tsts_actions(ecs* world) {
    zox_tsts_action_data_ui(world);
    zox_tsts_gizmo_owner(world);
    zox_tsts_placement_box(world);
    zox_tsts_placement_preview(world);
    zox_tsts_give(world);
}
