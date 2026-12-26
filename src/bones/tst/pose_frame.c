// tst: pose_frame, a near body's bones are turned by the pose of the same frame, by the real frames and every worker
//  - many arm skeletons (arm_skeleton.c) made near bodies, the first half with no shoulder: the shoulders shared out to the workers
//    otherwise than their skeletons are
//  - each frame every hand's target is moved after physics (zoxp_follow), its arm bent to it (arm_ik_system) and its bones turned on
//    their joints toward that (bone_bodies_system). The pose the joints had (JointPose) is that target's, worked out
//    again at the frame's end, not the one before's
//  - run: bash bsh/tst.sh pose_frame (zox_cores=<n>: that many workers)
#define zox_tst_pose_bodies 96
#define zox_tst_pose_frames 20
zox_tag(TstPosed);
static entity zox_tst_pose_shoulders[zox_tst_pose_bodies];
static int zox_tst_pose_now, zox_tst_pose_late, zox_tst_pose_seen;
static float zox_tst_pose_worst;

static float3 zox_tst_pose_target(ecs* world, entity shoulder, int frame) {
    const float3 at = zox_getv(zox_get_parent(world, zox_get_link(world, shoulder, SkeletonLink)), Position3D);
    const float turn = frame * 1.7f;
    return float3_add(at, (float3) { -0.18f + 0.15f * sinf(turn), 0.42f + 0.1f * cosf(turn), 0.18f });
}

void tst_pose_target_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(IKTarget);
    zox_sys_out(IKWeight);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(IKTarget, target);
        zox_sys_o(IKWeight, weight);
        target->value = zox_tst_pose_target(world, e, zox_tst_pose_now);
        weight->value = 1;
    }
    zox_sys_on_end();
} zoxd_system(tst_pose_target_system);

// every other worker is late to its arms: after the merge before the solve, before it
void tst_pose_slow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (it->count && zox_stage_index(world) % 2) {
        const double from = get_time_ms();
        while (get_time_ms() - from < 2) { }
    }
    zox_sys_on_end();
} zoxd_system(tst_pose_slow_system);

static byte zox_tst_pose_frame_ready(ecs* world) {
    if (!zox_tst_pose_now) {
        for (int i = 0; i < zox_tst_pose_bodies; i++) {
            const entity owner = zox_new();
            zox_setv(owner, Position3D, ((float3) { i * 3.0f, 0, 0 }));
            zox_setv(owner, Rotation3D, quaternion_identity);
            zox_tst_arm_skeleton_spawn(world, owner);
            zox_tst_pose_shoulders[i] = zox_tst_arm_shoulder;
            if (i >= zox_tst_pose_bodies / 2) {
                zox_add(zox_tst_arm_shoulder, TstPosed);
            } else {
                zox_remove(zox_tst_arm_shoulder, ShoulderBone);
            }
            bone_bodies_add(world, zox_tst_arm_skeleton);
        }
    }
    zox_tst_progress(zox_tst_pose_now);
    // a frame to have its body and one to be posed
    if (zox_tst_pose_now > 2) {
        float4 pose[zox_tst_pose_bodies][2];
        entity bones[zox_tst_pose_bodies][2];
        for (int i = 0; i < zox_tst_pose_bodies; i++) {
            ik_arm arm;
            if (i < zox_tst_pose_bodies / 2 || !ik_arm_find(world, zox_tst_pose_shoulders[i], &arm)) {
                bones[i][0] = 0;
                continue;
            }
            bones[i][0] = arm.bones[0];
            bones[i][1] = arm.bones[arm.length - 2];
            for (byte j = 0; j < 2; j++) {
                pose[i][j] = zox_getv(bones[i][j], JointPose);
            }
        }
        // its pose by its target, the same whatever its arm's at (weight 1)
        zox_run(world, zox_id(arm_ik_system));
        for (int i = 0; i < zox_tst_pose_bodies; i++) {
            for (byte j = 0; j < 2 && bones[i][0]; j++) {
                const float4 wants = zox_getv(bones[i][j], LocalRotation3D);
                const float off = 1 - fabsf(float4_dot(pose[i][j], wants));
                zox_tst_pose_worst = float_max(zox_tst_pose_worst, off);
                zox_tst_pose_late += off > 0.0001f;
                zox_tst_pose_seen++;
            }
        }
    }
    return ++zox_tst_pose_now > zox_tst_pose_frames;
}

static void zox_tst_pose_frame_check(ecs* world) {
    zox_log("[tst] [metric] pose_frame: [%i] bones seen, [%i] late, worst off [%f]", zox_tst_pose_seen, zox_tst_pose_late, zox_tst_pose_worst);
    zox_tst_check(zox_tst_pose_seen >= zox_tst_pose_bodies * (zox_tst_pose_frames - 2), "only [%i] bones were posed", zox_tst_pose_seen);
    zox_tst_check(!zox_tst_pose_late, "[%i] of [%i] bones were turned to a pose that isn't their frame's", zox_tst_pose_late, zox_tst_pose_seen);
    for (int i = 0; i < zox_tst_pose_bodies; i++) {
        zox_delete(zox_get_parent(world, zox_get_link(world, zox_tst_pose_shoulders[i], SkeletonLink)));
    }
}

static void zox_tsts_pose_frame(ecs* world) {
    zoxd_tag(TstPosed);
    zox_system(
        tst_pose_target_system,
        zoxp_follow,
        [out] IKTarget,
        [out] IKWeight,
        [none] bones.TstPosed
    );
    zox_system(
        tst_pose_slow_system,
        zox_lookup(world, "zoxp_locals_sync"),
        [none] bones.TstPosed
    );
    zox_tst_add("pose_frame", zox_tst_pose_frame_ready, zox_tst_pose_frame_check, 10);
    zox_tst_set_setup("pose_frame", NULL, 1);
}
