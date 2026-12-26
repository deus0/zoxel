// a body's bones made bodies on their joints (Jointed, sys/bodies.c), its skeleton weighed again (Mass 0: by the
//  bodies system, once its voxels are combined), its feet planted (ik/sys/feet.c)
//  - bone_bodies_make: for one being spawned, its links not to be read yet (its spawner hands them over)
void bone_bodies_make(ecs* world, entity owner, entity skeleton, const BoneLinks* bones) {
    zox_add(skeleton, SimulationNear);
    zox_add(skeleton, PlantFeet);
    zox_setv(skeleton, Mass, 0);
    // (a body just built has its bones' tags next frame: its limbs are found then, sys/handling.c)
    if (!zox_has(skeleton, Handling)) {
        zox_set(skeleton, Handling, { { 0 } });
    } else {
        zox_getm(skeleton, Handling)->value.limbed = 0;
    }
    if (zox_valid(owner) && !zox_has(owner, Grips3D)) {
        zox_add(owner, Grips3D);
    }
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (zox_valid(bone)) {
            zox_add(bone, Jointed);
            zox_setv(bone, Mass, 0);
            zox_setv(bone, Omega3D, float3_zero);
            zox_setv(bone, Alpha3D, float3_zero);
            zox_setv(bone, JointPose, quaternion_identity);   // a new bone has no turn to read yet
        }
    }
}

void bone_bodies_add(ecs* world, entity skeleton) {
    if (zox_valid(skeleton) && zox_has(skeleton, BoneLinks)) {
        const BoneLinks bones = *zox_get(skeleton, BoneLinks);     // the skeleton's tags move it, called with no commands waiting (a test's)
        bone_bodies_make(world, zox_get_parent(world, skeleton), skeleton, &bones);
    }
}

void bone_bodies_remove(ecs* world, entity skeleton) {
    if (!zox_valid(skeleton) || !zox_has(skeleton, BoneLinks)) {
        return;
    }
    balance_release(world, skeleton);
    zox_remove(skeleton, Handling);
    limbs_remove(world, skeleton);
    const entity owner = zox_get_parent(world, skeleton);
    if (zox_valid(owner) && zox_has(owner, Grips3D)) {
        zox_remove(owner, Grips3D);
    }
    zox_remove(skeleton, SimulationNear);
    zox_remove(skeleton, PlantFeet);
    zox_setv(skeleton, FeetDrop, 0);
    zox_remove(skeleton, Mass);
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (zox_valid(bone)) {
            if (zox_has(bone, FootPlant)) {
                zox_setv(bone, IKWeight, 0);    // the walk's swing has its legs again
                zox_setv(bone, FootStep, 0);
            }
            zox_remove(bone, Jointed);
            zox_remove(bone, Mass);
            zox_remove(bone, Omega3D);
            zox_remove(bone, Alpha3D);
            zox_remove(bone, JointPose);
        }
    }
}

// a character's body limp (dead, playing dead: sys/bodies.c) or its muscles back
void body_limp(ecs* world, entity character, byte limp) {
    const entity skeleton = get_skeleton(world, character);
    if (!zox_valid(skeleton)) {
        return;
    }
    if (limp) {
        zox_add(skeleton, Limp);
    } else {
        zox_remove(skeleton, Limp);
    }
}
