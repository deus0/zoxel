// game tests of characters: they play the game (the player, controllers/tst)
#include "arms_in_step.c"
#include "arm_reach.c"
#include "guard_steady.c"
#include "guard_pitch.c"
#include "realm_pause.c"
#include "feet_planted.c"
#include "head_camera.c"
#include "skeleton_render.c"

void zox_tsts_zoxel_characters(ecs* world) {
    zox_tsts_skeleton_render(world);
    zox_tsts_arms_in_step(world);
    zox_tsts_arm_reach(world);
    zox_tsts_guard_steady(world);
    zox_tsts_guard_pitch(world);
    zox_tsts_realm_pause(world);
    zox_tsts_feet_planted(world);
    zox_tsts_head_camera(world);
    static const char* app_tests[] = {
        "arm_reach", "arms_in_step", "guard_pitch", "guard_steady", "head_camera", "skeleton_render",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
}
