// tst: bone_pose, a near body's bone turns to its pose and stops there (sys/bodies.c bone_body_step)
//  - the arm skeleton fixture's head made a body, its pose stepped to the most a punch steps it (wound up to landed)
//  - at 30, 60 and 240 frames a second: it gets there, never past it (its muscles only slowed it as fast as they sped
//    it up: a punch's chest went to twice its twist and rang back)
//  - pushed off its pose it still turns off it, and comes back
//  - run: bash bsh/tst.sh bone_pose
#define zox_tst_bp_turn 0.65f

// steps the bone to a turn about its up for some seconds, returns the most it reached
static float zox_tst_bp_run(ecs* world, entity bone, float turn, float dt, float seconds, float* last) {
    float most = -1000;
    for (int i = 0; i < (int) (seconds / dt); i++) {
        zox_setv(bone, LocalRotation3D, quaternion_from_axis_angle(float3_up, turn));
        bone_body_step(world, bone, dt, bone_pose_rate, 0, NULL);
        const float4 at = zox_getv(bone, LocalRotation3D);
        zox_setv(bone, Rotation3D, at);     // as the hierarchy leaves it, its parent unturned
        *last = physics3_rotation_turn(at).y;
        most = fmaxf(most, *last);
    }
    return most;
}

byte zox_tst_bone_pose_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_bone_pose_check(ecs* world) {
    zox_tst_arm_skeleton_spawn(world, 0);
    const entity bone = zox_tst_arm_head;
    zox_add(bone, Jointed);
    const float steps[] = { 1 / 30.0f, 1 / 60.0f, 1 / 240.0f };
    for (int i = 0; i < 3; i++) {
        zox_setv(bone, Rotation3D, quaternion_identity);
        zox_setv(bone, Omega3D, float3_zero);
        zox_setv(bone, Alpha3D, float3_zero);
        zox_setv(bone, JointPose, quaternion_identity);
        float last = 0;
        const float most = zox_tst_bp_run(world, bone, zox_tst_bp_turn, steps[i], 0.5f, &last);
        zox_log("[tst] bone_pose: at [%.0f] fps to [%.2f], the most [%.3f], ends [%.3f]", 1 / steps[i], zox_tst_bp_turn, most, last);
        zox_tst_check(fabsf(last - zox_tst_bp_turn) < 0.01f, "at [%.0f] fps it didn't reach its pose [%.3f]", 1 / steps[i], last);
        zox_tst_check(most < zox_tst_bp_turn + 0.01f, "at [%.0f] fps it turned past its pose [%.3f]", 1 / steps[i], most);
        zox_setv(bone, Omega3D, ((float3) { 0, 10, 0 }));
        const float pushed = zox_tst_bp_run(world, bone, zox_tst_bp_turn, steps[i], 0.5f, &last);
        zox_tst_check(pushed > zox_tst_bp_turn + 0.05f, "at [%.0f] fps a push didn't turn it off its pose [%.3f]", 1 / steps[i], pushed);
        zox_tst_check(fabsf(last - zox_tst_bp_turn) < 0.01f, "at [%.0f] fps pushed, it didn't come back [%.3f]", 1 / steps[i], last);
    }
}

void zox_tsts_bone_pose(ecs* world) {
    (void) world;
    zox_tst_add("bone_pose", zox_tst_bone_pose_ready, zox_tst_bone_pose_check, 10);
    zox_tst_set_setup("bone_pose", NULL, 1);
}
