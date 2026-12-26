#include "gizmo_owner.c"
#include "data_ui.c"
#include "held_fixture.c"
#include "placement_box.c"
#include "placement_preview.c"
#include "give.c"
#include "sword_off.c"
#include "realm_skills.c"
#include "castbar_fill.c"
#include "arm_guard.c"
#include "hold_waits.c"

void zox_tsts_actions(ecs* world) {
    zox_tsts_action_data_ui(world);
    zox_tsts_gizmo_owner(world);
    zox_tsts_placement_box(world);
    zox_tsts_placement_preview(world);
    zox_tsts_give(world);
    zox_tsts_sword_off(world);
    zox_tst_add("action_realm_skills", zox_tst_action_realm_skills_ready, NULL, 10);
    zox_tst_set_setup("action_realm_skills", NULL, 1);
    zox_tst_add("castbar_fill", zox_tst_castbar_fill_ready, NULL, 10);
    zox_tst_set_setup("castbar_fill", NULL, 1);
    zox_tst_add("hold_waits", zox_tst_maths_ready, zox_tst_hold_waits_check, 10);
    zox_tst_add("arm_guard", zox_tst_arm_guard_ready, NULL, 30);
    zox_tst_set_setup("arm_guard", NULL, 1);
}
