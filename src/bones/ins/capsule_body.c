// A chibi body of capsules on a character's skeleton: a big round head, a small body, short limbs with mittens
//  - no voxels or parts: a bone each of the table, capsule meshes its children; the walk, balance and hands work it as any
//    skeleton (doc/modules/bones.md)
//  - the table's in heights: 0 its soles, 1 its head's top, scaled to the height asked for, its owner's middle half way up
//  - left (+x) limbs are in the table, the right ones mirrored
typedef struct { byte hinge; float min, max, cone; } capsule_joint;      // as part_joint (parts/sys/bones.c): radians, cone 0 none
typedef struct {
    capsule_joint joints;
    byte parent;            // its index
    byte sided;             // both sides
    float3 joint, middle, half;
} capsule_bone;

enum { capsule_chest, capsule_hips, capsule_head, capsule_shoulder, capsule_upper, capsule_fore, capsule_hand,
    capsule_thigh, capsule_calf, capsule_foot, capsule_bones };

static const capsule_bone capsule_bone_table[capsule_bones] = {
    { { 0, 0, 0, 0 }, 0, 0, { 0, 0.36f, 0 }, { 0, 0.36f, 0 }, { 0.13f, 0.1f, 0.12f } },
    { { 0, -0.8f, 0.8f, 1.6f }, capsule_chest, 0, { 0, 0.28f, 0 }, { 0, 0.24f, 0 }, { 0.12f, 0.06f, 0.11f } },
    { { 0, -1.4f, 1.4f, 1.1f }, capsule_chest, 0, { 0, 0.48f, 0 }, { 0, 0.72f, 0 }, { 0.27f, 0.26f, 0.26f } },
    { { 0, -0.4f, 0.4f, 0.4f }, capsule_chest, 1, { 0.1f, 0.42f, 0 }, { 0.12f, 0.42f, 0 }, { 0.03f, 0.03f, 0.03f } },
    { { 0, -1.8f, 1.8f, 3.0f }, capsule_shoulder, 1, { 0.145f, 0.42f, 0 }, { 0.15f, 0.345f, 0 }, { 0.04f, 0.09f, 0.04f } },
    { { 1, -2.8f, 0.3f, 0.4f }, capsule_upper, 1, { 0.155f, 0.27f, 0 }, { 0.157f, 0.205f, 0 }, { 0.04f, 0.08f, 0.04f } },
    { { 0, -1.6f, 1.6f, 1.4f }, capsule_fore, 1, { 0.16f, 0.14f, 0 }, { 0.16f, 0.1f, 0 }, { 0.05f, 0.05f, 0.05f } },
    { { 0, -1.0f, 1.0f, 2.2f }, capsule_hips, 1, { 0.07f, 0.235f, 0 }, { 0.07f, 0.19f, 0 }, { 0.055f, 0.07f, 0.055f } },
    { { 1, -0.3f, 3.0f, 0.4f }, capsule_thigh, 1, { 0.07f, 0.145f, 0 }, { 0.07f, 0.1f, 0 }, { 0.05f, 0.07f, 0.05f } },
    { { 1, -1.0f, 1.0f, 0.6f }, capsule_calf, 1, { 0.07f, 0.055f, 0 }, { 0.07f, 0.05f, 0.03f }, { 0.055f, 0.05f, 0.085f } },
};

// a capsule on a bone: its middle, its length along an axis (0 a ball)
enum { capsule_fur, capsule_pale, capsule_dark, capsule_blush, capsule_leaf };
typedef struct {
    byte bone;
    byte sided;
    byte tint;
    byte axis;              // 0 y, 1 z (ahead)
    float3 middle;
    float radius, height;
} capsule_look;

static const capsule_look capsule_looks[] = {
    { capsule_chest, 0, capsule_fur, 0, { 0, 0.33f, 0 }, 0.14f, 0.36f },
    { capsule_chest, 0, capsule_pale, 0, { 0, 0.32f, 0.035f }, 0.118f, 0.3f },
    { capsule_hips, 0, capsule_fur, 1, { 0, 0.24f, -0.15f }, 0.055f, 0.13f },          // a stub of a tail
    { capsule_head, 0, capsule_fur, 0, { 0, 0.72f, 0 }, 0.265f, 0.53f },
    { capsule_head, 0, capsule_pale, 0, { 0, 0.65f, 0.2f }, 0.1f, 0.2f },              // its muzzle
    { capsule_head, 0, capsule_dark, 0, { 0, 0.69f, 0.295f }, 0.026f, 0.052f },        // its nose
    { capsule_head, 1, capsule_dark, 0, { 0.115f, 0.73f, 0.222f }, 0.03f, 0.09f },     // eyes
    { capsule_head, 1, capsule_blush, 0, { 0.165f, 0.655f, 0.17f }, 0.042f, 0.084f },  // cheeks
    { capsule_head, 1, capsule_fur, 0, { 0.185f, 0.93f, 0 }, 0.08f, 0.16f },           // ears
    { capsule_head, 1, capsule_pale, 0, { 0.187f, 0.93f, 0.032f }, 0.056f, 0.112f },
    { capsule_head, 0, capsule_leaf, 0, { 0, 1.02f, 0 }, 0.016f, 0.12f },              // a sprout on its head
    { capsule_head, 1, capsule_leaf, 0, { 0.04f, 1.09f, 0 }, 0.036f, 0.072f },
    { capsule_upper, 1, capsule_fur, 0, { 0.15f, 0.345f, 0 }, 0.043f, 0.22f },
    { capsule_fore, 1, capsule_fur, 0, { 0.157f, 0.205f, 0 }, 0.04f, 0.2f },
    { capsule_hand, 1, capsule_pale, 0, { 0.16f, 0.1f, 0 }, 0.052f, 0.11f },
    { capsule_thigh, 1, capsule_fur, 0, { 0.07f, 0.19f, 0 }, 0.056f, 0.18f },
    { capsule_calf, 1, capsule_fur, 0, { 0.07f, 0.1f, 0 }, 0.05f, 0.17f },
    { capsule_foot, 1, capsule_pale, 1, { 0.07f, 0.05f, 0.03f }, 0.05f, 0.17f },
};

static inline float3 capsule_side(float3 at, byte right, float height) {
    return float3_scale((float3) { right ? -at.x : at.x, at.y, at.z }, height);
}

// what the walk, the ik and the balance look for on a bone (as parts/sys/bones.c gives a part's)
static void capsule_bone_role(ecs* world, entity skeleton, entity e, int k, byte right) {
    if (k == capsule_hips) {
        zox_add(e, HipsBone);
    } else if (k == capsule_head) {
        zox_add(e, HeadBone);
        zox_link(world, skeleton, HeadBoneLink, e);
    } else if (k == capsule_upper || k == capsule_fore) {
        zox_add(e, ArmBone);
    } else if (k == capsule_hand) {
        zox_add(e, HandBone);
        if (right) {
            zox_link(world, skeleton, HandBoneLink, e);
        }
    }
    if (k != capsule_shoulder && k != capsule_thigh) {
        return;
    }
    zox_add_id(e, k == capsule_shoulder ? zox_id(ShoulderBone) : zox_id(ThighBone));
    zox_setv(e, SwingState, 1);
    zox_setv(e, SwingAngle, 28);
    zox_setv(e, IKTarget, float3_zero);
    zox_setv(e, IKWeight, 0);
    if (k == capsule_shoulder) {
        zox_setv(e, IKTargetRotation, quaternion_identity);
        if (right) {
            zox_link(world, skeleton, ShoulderBoneLink, e);
        } else {
            zox_link(world, skeleton, OffShoulderBoneLink, e);
        }
        return;
    }
    zox_setv(e, FootPlant, float3_zero);
    zox_setv(e, FootFacing, float3_zero);
    zox_setv(e, FootStepFrom, float3_zero);
    zox_setv(e, FootLift, 0);
    zox_setv(e, FootStep, 0);
}

// a hinge about x, or a ball about its line
static void capsule_joint_set(ecs* world, entity e, const capsule_joint* j, float3 line) {
    if (!j->cone) {
        return;
    }
    zox_add_id(e, j->hinge ? zox_id(JointHinge) : zox_id(JointBall));
    zox_setv(e, JointAxis, (j->hinge ? (float3) { 1, 0, 0 } : float3_normalize(line)));
    zox_setv(e, JointLimits, ((float2) { j->min, j->max }));
    zox_setv(e, JointCone, j->cone);
}

static void capsule_look_add(ecs* world, entity bone, const capsule_look* look, float3 joint, byte right, float height, color_rgb fur) {
    const color_rgb tints[] = { fur, { 250, 232, 205 }, { 45, 35, 45 }, { 245, 150, 140 }, { 110, 185, 90 } };
    const entity e = spawn_capsule_mesh(world, bone, look->radius * height, look->height * height, tints[look->tint]);
    zox_setv(e, LocalPosition3D, float3_sub(capsule_side(look->middle, right, height), joint));
    if (look->axis) {
        zox_setv(e, LocalRotation3D, quaternion_from_axis_angle((float3) { 1, 0, 0 }, (float) M_PI / 2));
    }
}

// its skeleton, near (its bones bodies, its hands its own) from the start
entity spawn_capsule_body(ecs* world, entity character, float height, float mass, color_rgb fur) {
    zox_add(character, SkeletonOwner);
    zox_setv(character, Mass, mass);
    const entity skeleton = spawn_skeleton(world, character);
    BoneLinks links = { 0 };
    initialize_BoneLinks(&links, 0);
    entity bones[capsule_bones][2];
    const float3 middle = { 0, 0.5f * height, 0 };
    for (int k = 0; k < capsule_bones; k++) {
        const capsule_bone* b = &capsule_bone_table[k];
        for (byte right = 0; right <= b->sided; right++) {
            const capsule_bone* above = &capsule_bone_table[b->parent];
            const float3 joint = capsule_side(b->joint, right, height), at = float3_sub(joint, middle);
            const entity parent = k ? bones[b->parent][above->sided && right] : skeleton;
            const entity e = bones[k][right] = spawn_body_bone(world, prefab_bone, skeleton, parent, at,
                k ? float3_sub(joint, capsule_side(above->joint, right, height)) : at, float3_scale(b->half, height));
            zox_setv(e, BoneCentre, float3_sub(capsule_side(b->middle, right, height), middle));
            add_to_BoneLinks(&links, e);
            capsule_bone_role(world, skeleton, e, k, right);
            capsule_joint_set(world, e, &b->joints, float3_sub(capsule_side(b->middle, right, height), joint));
            for (uint i = 0; i < sizeof(capsule_looks) / sizeof(*capsule_looks); i++) {
                const capsule_look* look = &capsule_looks[i];
                if (look->bone != k) {
                    continue;
                }
                capsule_look_add(world, e, look, joint, right, height, fur);
                if (look->sided && !b->sided) {
                    capsule_look_add(world, e, look, joint, 1, height, fur);
                }
            }
        }
    }
    zox_set_ptr(skeleton, BoneLinks, links);
    bone_bodies_make(world, character, skeleton, &links);
    dispose_BoneLinks(&links);
    zox_add(character, SimulationNear);
    return skeleton;
}
