// tst: camera_view_bone, the first person camera's bone: the head, the chest (the skeleton's root bone) without one
//  - a skeleton with a root bone and a head under it: the head; its head unlinked: the root, so a body built without
//      a head still takes the camera and the view opens (load_dark_hold waits for the camera on the body)

static byte zox_tst_view_bone_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_view_bone_check(ecs* world) {
    const entity skeleton = zox_new();
    const entity chest = zox_new();
    zox_add(chest, Bone);
    zox_set_parent(world, chest, skeleton);
    const entity head = zox_new();
    zox_add(head, Bone);
    zox_add(head, HeadBone);
    zox_set_parent(world, head, chest);
    zox_link(world, skeleton, HeadBoneLink, head);
    zox_tst_check(camera_view_bone(world, skeleton) == head, "with a head the camera's bone isn't it");
    zox_unlink(world, skeleton, HeadBoneLink, head);
    zox_tst_check(camera_view_bone(world, skeleton) == chest, "without a head the camera's bone isn't the chest");
    zox_delete(head);
    zox_delete(chest);
    zox_delete(skeleton);
}
