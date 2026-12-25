// A skeleton, spawned as a child of its owner, i.e. a character
//  - bones are its children, linked with BoneLinks, HeadBoneLink, HandBoneLink, ShoulderBoneLink
//  - a skeleton_mesh child per render depth, built from its owners vox (VoxLink)
//  - holds animation state: WalkState, CrouchState, RunBlend, AirBlend, LandDip, JumpCrouch, RaiseShoulder, SwingStart, SwingSpeed, SwingKind, SwingTarget, SpineTwist
//  - its transform follows its owner
entity spawn_prefab_skeleton(ecs *world) {
    zox_prefab();
    zox_prefab_name("skeleton");
    zox_add(e, Skeleton);
    zox_setv(e, BoneLinks, 0);
    // Animation
    zox_setv(e, RaiseShoulder, 0);
    zox_setv(e, WalkState, 0);
    zox_setv(e, CrouchState, 0);
    zox_setv(e, CrouchBlend, 0);
    zox_setv(e, RunBlend, 0);
    zox_setv(e, AirBlend, 0);
    zox_setv(e, LandDip, 0);
    zox_setv(e, WalkBob, 0);
    zox_setv(e, JumpCrouch, 0);
    zox_setv(e, MotionVelocity, float3_zero);
    zox_setv(e, MotionLean, float3_zero);
    zox_setv(e, FeetDrop, 0);
    zox_set(e, Balance, { 0 });
    zox_setv(e, HeadLook, quaternion_identity);
    zox_setv(e, SwingStart, 0);
    zox_setv(e, SwingSpeed, 0);
    zox_setv(e, SwingKind, zox_swing_punch);
    zox_setv(e, SwingTarget, float3_zero);
    zox_setv(e, SwingAction, 0);
    zox_setv(e, SwingMark, 0);
    zox_setv(e, SpineTwist, 0);
    zox_setv(e, SpineTwistHead, 0);
    zox_setv(e, SpineLeanHead, quaternion_identity);
    zox_setv(e, LookTarget, 0);     // its head turns to it (head_look_system), kept over its bones rebuilding
    zox_setv(e, SwingPhase, 0);   // its limbs swing in step by these (arm_control.c)
    zox_setv(e, SwingBlend, 0);
    // Transforms
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, float4_identity);
    zox_setv(e, Scale1, 1);
    zox_setv(e, LocalPosition3D, float3_zero);
    zox_setv(e, LocalRotation3D, quaternion_identity);
    // TODO: Add this to prefab in settings
    if (is_paint_skeletons) {
        zox_add(e, PaintedSkeleton);
    }
    return e;
}
