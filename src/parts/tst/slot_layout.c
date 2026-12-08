static byte zox_tst_parts_slot_layout_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_parts_slot_layout_check(ecs* world) {
    const entity character = zox_new();
    const entity skeleton = zox_new();
    zox_add(skeleton, BoneLinks);
    zox_set_parent_non_fragment(world, skeleton, character);
    zox_link(world, character, SkeletonLink, skeleton);
    BoneLinks* links = zox_getm(skeleton, BoneLinks);
    entity slots[3];
    const float3 positions[3] = { { -1, 1, 0 }, { 0, 0, 0 }, { 1, -1, 0 } };
    for (byte i = 0; i < 3; i++) {
        slots[i] = zox_new();
        zox_add(slots[i], Slot);
        zox_set_parent_non_fragment(world, slots[i], character);
        const entity bone = zox_new();
        zox_setv(bone, BoneSlot, slots[i]);
        zox_setv(bone, BoneCentre, positions[i]);
        zox_setv(bone, BoneSize, float3_single(0.2f));
        zox_set_parent_non_fragment(world, bone, skeleton);
        add_to_BoneLinks(links, bone);
    }
    int indices[3];
    parts_slot_cells(world, character, slots, 3, (byte2) { 2, 2 }, indices);
    zox_tst_check(indices[0] == 0 && indices[1] == 1 && indices[2] == 3,
        "bone positions mapped to cells [%i %i %i], expected [0 1 3]", indices[0], indices[1], indices[2]);

    const entity parent = zox_new();
    const entity child = zox_new();
    zox_add(parent, Slot);
    zox_add(child, Slot);
    zox_setv(child, SlotAnchor, body_anchor_left);
    zox_set_parent_non_fragment(world, parent, character);
    zox_set_parent_non_fragment(world, child, parent);
    const entity bone = zox_new();
    zox_setv(bone, BoneSlot, parent);
    zox_setv(bone, BoneCentre, float3_zero);
    zox_setv(bone, BoneSize, float3_single(1));
    zox_set_parent_non_fragment(world, bone, skeleton);
    add_to_BoneLinks(links, bone);
    const entity pair[2] = { parent, child };
    int pair_indices[2];
    parts_slot_cells(world, character, pair, 2, (byte2) { 2, 1 }, pair_indices);
    zox_tst_check(pair_indices[0] == 1 && pair_indices[1] == 0,
        "an empty left slot and its parent mapped to [%i %i], not left then centre", pair_indices[0], pair_indices[1]);
    zox_delete(character);
}

void zox_tsts_parts_slot_layout(ecs* world) {
    (void) world;
    zox_tst_add("parts_slot_layout", zox_tst_parts_slot_layout_ready, zox_tst_parts_slot_layout_check, 10);
}
