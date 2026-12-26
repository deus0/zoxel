// A fixture: a bare skeleton with an upper body and one arm, for poses, swings and IK without a body or game
//  - its owner (given, or a bare one with a place and rotation), the skeleton, a chest with the hips under it (the
//    spine: spine_bones_find), the head on the chest with a first person camera, the right arm: shoulder (as
//    generated, its IKWeight 1), bicep, elbow and hand, linked as a generated body links them (HeadBoneLink, ShoulderBoneLink, HandBoneLink)
//  - the chest sits at the skeleton's origin unturned: its children are where they'd be on the skeleton itself
//  - placed at once (transform3_children_system run directly)
entity zox_tst_arm_owner = 0;
entity zox_tst_arm_skeleton = 0;
entity zox_tst_arm_chest = 0;
entity zox_tst_arm_hips = 0;
entity zox_tst_arm_head = 0;
entity zox_tst_arm_shoulder = 0;
entity zox_tst_arm_hand = 0;
entity zox_tst_arm_camera = 0;

static entity zox_tst_arm_bone(ecs* world, entity parent, float3 position, float3 local) {
    const entity e = spawn_body_bone(world, prefab_bone, zox_tst_arm_skeleton, parent, position, local, float3_zero);
    add_to_BoneLinks(zox_getm(zox_tst_arm_skeleton, BoneLinks), e);
    return e;
}

// the skeleton on owner (0 for a bare one at the origin)
entity zox_tst_arm_skeleton_spawn(ecs* world, entity owner) {
    if (!owner) {
        owner = zox_new();
        zox_setv(owner, Position3D, float3_zero);
        zox_setv(owner, Rotation3D, quaternion_identity);
    }
    zox_tst_arm_owner = owner;
    zox_tst_arm_skeleton = spawn_skeleton(world, owner);
    zox_tst_arm_chest = zox_tst_arm_bone(world, zox_tst_arm_skeleton, float3_zero, float3_zero);
    zox_tst_arm_hips = zox_tst_arm_bone(world, zox_tst_arm_chest, (float3) { 0, -0.1f, 0 }, (float3) { 0, -0.1f, 0 });
    zox_add(zox_tst_arm_hips, HipsBone);
    zox_tst_arm_head = zox_tst_arm_bone(world, zox_tst_arm_chest, (float3) { 0, 0.5f, 0 }, (float3) { 0, 0.5f, 0 });
    zox_add(zox_tst_arm_head, HeadBone);
    zox_set_link(world, zox_tst_arm_skeleton, HeadBoneLink, zox_tst_arm_head);
    zox_tst_arm_camera = zox_new();
    zox_add(zox_tst_arm_camera, Camera);
    zox_setv(zox_tst_arm_camera, Position3D, float3_zero);
    zox_setv(zox_tst_arm_camera, Rotation3D, quaternion_identity);
    zox_setv(zox_tst_arm_camera, LocalPosition3D, ((float3) { 0, 0.05f, -0.03f }));
    zox_setv(zox_tst_arm_camera, LocalRotation3D, quaternion_identity);
    zox_set_parent_non_fragment(world, zox_tst_arm_camera, zox_tst_arm_head);
    zox_tst_arm_shoulder = zox_tst_arm_bone(world, zox_tst_arm_chest, (float3) { -0.18f, 0.42f, 0 },
        (float3) { -0.18f, 0.42f, 0 });
    // as a generated body's shoulder (parts/sys/bones.c), its ik weighed in fully (the systems driving it set it)
    zox_add(zox_tst_arm_shoulder, ShoulderBone);
    zox_setv(zox_tst_arm_shoulder, SwingState, 1);
    zox_setv(zox_tst_arm_shoulder, SwingAngle, 28);
    zox_setv(zox_tst_arm_shoulder, IKTarget, float3_zero);
    zox_setv(zox_tst_arm_shoulder, IKWeight, 1);
    zox_set_link(world, zox_tst_arm_skeleton, ShoulderBoneLink, zox_tst_arm_shoulder);
    const entity bicep = zox_tst_arm_bone(world, zox_tst_arm_shoulder, (float3) { -0.18f, 0.42f, 0 }, float3_zero);
    zox_add(bicep, ArmBone);
    const entity elbow = zox_tst_arm_bone(world, bicep, (float3) { -0.18f, 0.26f, 0 },
        (float3) { 0, -0.16f, 0 });
    zox_add(elbow, ArmBone);
    zox_tst_arm_hand = zox_tst_arm_bone(world, elbow, (float3) { -0.18f, 0.10f, 0 }, (float3) { 0, -0.16f, 0 });
    zox_add(zox_tst_arm_hand, HandBone);
    zox_set_link(world, zox_tst_arm_skeleton, HandBoneLink, zox_tst_arm_hand);
    zox_run(world, zox_id(transform3_children_system));
    return zox_tst_arm_skeleton;
}
