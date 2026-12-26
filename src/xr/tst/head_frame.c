// tst: xr_head_frame, a near body's head is turned to where the headset is that same frame
//  - on the XR body fixture, its bones made bodies on their joints (bone_bodies_add, as a game's), the headset turned from side to
//    side each frame: the pose the head's joint had (JointPose) is the headset's of that frame, not the one before's
//  - the head is posed by the camera's worker, turned by the skeleton's: a merge between them (xr_head_sync_system). One camera
//    and one body can fall to the same worker, so the merge is looked for too
//  - run: bash bsh/tst.sh xr_head_frame
static int zox_tst_xr_head_frames;
static float zox_tst_xr_head_worst;

static byte zox_tst_xr_head_frame_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    const entity skeleton = get_skeleton(world, character);
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    const int f = zox_tst_xr_head_frames++;
    zox_tst_progress(f);
    if (!f) {
        bone_bodies_add(world, skeleton);
    } else if (f > 2) {
        const float4 chest = zox_getv(zox_get_parent(world, head), LocalRotation3D);
        const float4 wants = quaternion_rotate(quaternion_inverse(chest), xr_body_head_local(world, character, xr_head_now_rotation));
        const float off = 2 * acosf(float_min(1, fabsf(float4_dot(wants, zox_getv(head, JointPose)))));
        zox_tst_xr_head_worst = float_max(zox_tst_xr_head_worst, off);
    }
    xr_script_head_euler = (float3) { 0, 0.5f * sinf(f * 1.3f), 0 };
    return f > 40;
}

static void zox_tst_xr_head_frame_check(ecs* world) {
    zox_log("[tst] [metric] xr_head_frame: the head's pose off the headset [%.4f] radians", zox_tst_xr_head_worst);
    zox_tst_check(zox_tst_xr_head_worst < 0.02f, "the head was turned [%.3f] radians off the headset", zox_tst_xr_head_worst);
    zox_tst_check(zox_tst_merged_between(world, "xr_head_bone_system", "bone_bodies_system"),
        "the head's bones are turned to it while another worker poses it");
}

static void zox_tsts_xr_head_frame(ecs* world) {
    (void) world;
    zox_tst_add("xr_head_frame", zox_tst_xr_head_frame_ready, zox_tst_xr_head_frame_check, 30);
    zox_tst_set_setup("xr_head_frame", zox_tst_xr_stick_setup, 1);
}
