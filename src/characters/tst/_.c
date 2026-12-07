#include "character.c"
#include "arms_in_step.c"
#include "arm_reach.c"
#include "punch_motion.c"
#include "swing_motion.c"
#include "place_glance.c"
#include "guard_steady.c"
#include "guard_pitch.c"
#include "realm_pause.c"
#include "feet_planted.c"
#include "head_camera.c"
#include "footsteps.c"
#include "swim.c"
#include "doorway.c"
#include "character_light.c"
#include "step_gap.c"
#include "save_home.c"
#include "model_seed.c"
#include "skeleton_render.c"

void zox_tsts_characters(ecs* world) {
#ifndef zox_module_universe
    zox_tsts_skeleton_render(world);
#endif
    zox_tsts_punch_motion(world);
#ifndef zox_module_universe
    zox_tsts_arms_in_step(world);
    zox_tsts_arm_reach(world);
#endif
    zox_tsts_swing_motion(world);
    zox_tsts_place_glance(world);
#ifndef zox_module_universe
    zox_tsts_guard_steady(world);
    zox_tsts_guard_pitch(world);
    zox_tsts_realm_pause(world);
    zox_tsts_feet_planted(world);
    zox_tsts_head_camera(world);
#endif
    zox_tsts_footsteps(world);
    zox_tsts_swim(world);
    zox_tsts_doorway(world);
    zox_tsts_character_light(world);
    zox_tsts_step_gap(world);
    zox_tst_add("character_home_save", zox_tst_character_home_save_ready, zox_tst_character_home_save_check, 30);
    zox_tst_set_setup("character_home_save", NULL, 1);
    zox_tst_add("character_model_seed", zox_tst_character_model_seed_ready, zox_tst_character_model_seed_check, 30);
    zox_tst_set_setup("character_model_seed", NULL, 1);
#ifndef zox_module_universe
    static const char* app_tests[] = {
        "arm_reach", "arms_in_step", "guard_pitch", "guard_steady", "head_camera", "skeleton_render",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
#endif
}
