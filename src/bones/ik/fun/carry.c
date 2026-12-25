// a bone's ik onto the bone replacing it (a skeleton rebuilt, parts/sys/bones.c): its reach, its hold, its planted foot
//  - a new bone's weight starts at 0: a held item's raised arm dropped to its swing and eased back up, a flicker
//    every time a part came off or on (tst bone_rebuild)
//  - set deferred, after the new bone's spawn values, so these land last
static inline void ik_carry(ecs* world, entity from, entity to) {
    if (!zox_valid(from) || !zox_has(from, IKWeight)) {
        return;
    }
    zox_setv(to, IKWeight, zox_getv(from, IKWeight));
    zox_setv(to, IKTarget, zox_getv(from, IKTarget));
    if (zox_has(from, IKPole)) {
        zox_setv(to, IKPole, zox_getv(from, IKPole));
    }
    if (zox_has(from, IKTargetRotation)) {
        zox_setv(to, IKTargetRotation, zox_getv(from, IKTargetRotation));
    }
    if (zox_has(from, IKHeld)) {
        zox_add(to, IKHeld);
    }
    if (zox_has(from, FootPlant)) {
        zox_setv(to, FootPlant, zox_getv(from, FootPlant));
        zox_setv(to, FootStepFrom, zox_getv(from, FootStepFrom));
        zox_setv(to, FootStep, zox_getv(from, FootStep));
        zox_setv(to, FootFacing, zox_getv(from, FootFacing));
    }
}
