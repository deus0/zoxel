// tst: hold_waits, an item picked before its holder's bones are made isn't held on its body, it waits for the hand
//  - bare: a character with an item active, its skeleton with no bones, then with its hand
//  - run: bash bsh/tst.sh hold_waits
static void zox_tst_hold_waits_check(ecs* world) {
    const entity item = zox_ins(world, prefab_item);
    const entity skeleton = zox_new();
    zox_setv(skeleton, BoneLinks, 0);
    const entity e = zox_new();
    zox_add(e, Character);
    zox_add(e, SkeletonOwner);
    zox_setv(e, ActiveAction, item);
    zox_setv(e, ActiveActionDirty, zox_dirty_active);
    zox_link(world, e, SkeletonLink, skeleton);
    zox_run(world, zox_id(active_action_hold_system));
    zox_tst_check(!zox_has(skeleton, HoldingItem), "it's held with no bones to hold it");
    const entity hand = zox_new();
    add_to_BoneLinks(zox_getm(skeleton, BoneLinks), hand);
    zox_link(world, skeleton, HandBoneLink, hand);
    zox_run(world, zox_id(active_action_hold_system));
    zox_tst_check(zox_has(skeleton, HoldingItem), "it isn't held with a hand there");
    zox_delete(e);
    zox_delete(skeleton);
    zox_delete(hand);
    zox_delete(item);
}
