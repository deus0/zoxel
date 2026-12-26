// Bones tests, and test helpers for skeletons shared by the modules above
//  - zox_tst_arm_skeleton_spawn (arm_skeleton.c): a bare skeleton with an upper body, one arm and a head camera
//  - zox_tst_head_camera: the first person camera on a skeleton's head bone (attached by controllers), 0 if none
//  - zox_tst_head_camera_pitch: that camera pitched, as mouse look does (controllers3/sys/rotation.c)
#include "arm_skeleton.c"

entity zox_tst_head_camera(ecs* world, entity skeleton) {
    const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    return zox_valid(head) ? zox_get_child_by_id(world, head, zox_id(Camera)) : 0;
}

// pitches the first person camera on a skeleton's head (radians, up positive), 0 if it has none
entity zox_tst_head_camera_pitch(ecs* world, entity skeleton, float pitch) {
    const entity camera = zox_tst_head_camera(world, skeleton);
    if (zox_valid(camera)) {
        zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { pitch, is_camera_positive_z ? M_PI : 0, 0 }));
    }
    return camera;
}

#include "punch_motion.c"
#include "bone_pose.c"
#include "swing_motion.c"
#include "place_glance.c"
#include "skeleton_reach.c"
#include "pose_frame.c"
#include "skeleton_arms_step.c"
#include "skeleton_guard_steady.c"
#include "skeleton_run_stop.c"
#include "finger_curl.c"
#include "walk_motion.c"
#include "walk_body.c"
#include "feet_planted.c"
#include "locomotion.c"
#include "leg_joints.c"
#include "locomotion_shoved.c"
#include "balance_body.c"
#include "balance_shoved.c"
#include "balance_steady.c"
#include "balance_held.c"
#include "perf_locomotion.c"
#include "../handling/tst/_.c"
#include "render_depth_mesh.c"
#include "bounds_unlock.c"

void zox_tsts_bones(ecs* world) {
    zox_tsts_punch_motion(world);
    zox_tsts_bone_pose(world);
    zox_tsts_swing_motion(world);
    zox_tsts_place_glance(world);
    zox_tsts_skeleton_reach(world);
    zox_tsts_pose_frame(world);
    zox_tsts_skeleton_arms_step(world);
    zox_tsts_skeleton_guard_steady(world);
    zox_tsts_skeleton_run_stop(world);
    zox_tsts_finger_curl(world);
    zox_tsts_walk_motion(world);
    zox_tsts_feet_planted(world);
    zox_tsts_locomotion(world);
    zox_tsts_leg_joints(world);
    zox_tsts_locomotion_shoved(world);
    zox_tsts_perf_locomotion();
    zox_tsts_handling();
    zox_tsts_balance_shoved();
    zox_tsts_balance_steady();
    zox_tsts_balance_held();
    zox_tsts_render_depth_mesh(world);
    zox_tsts_bounds_unlock();
}
