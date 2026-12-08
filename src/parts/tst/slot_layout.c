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
    int2 layout_positions[3];
    parts_slot_positions(world, character, slots, 3, int2_single(128), 16, 4, 0, layout_positions);
    zox_tst_check(layout_positions[0].x < layout_positions[1].x && layout_positions[1].x < layout_positions[2].x &&
        layout_positions[0].y > layout_positions[1].y && layout_positions[1].y > layout_positions[2].y,
        "bone positions did not retain their explicit left-to-right, top-to-bottom layout");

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
    int2 pair_positions[2];
    parts_slot_positions(world, character, pair, 2, (int2) { 128, 32 }, 16, 4, 0, pair_positions);
    zox_tst_check(pair_positions[1].x < pair_positions[0].x && pair_positions[1].y == pair_positions[0].y,
        "an empty left slot was not explicitly left of its parent");

    entity angle_slots[2];
    const byte3 angle_points[2] = { { 0, 0, 1 }, { 1, 0, 0 } };
    for (byte i = 0; i < 2; i++) {
        angle_slots[i] = zox_new();
        zox_add(angle_slots[i], Slot);
        zox_setv(angle_slots[i], PartPosition, angle_points[i]);
        zox_setv(angle_slots[i], PartSize, byte3_single(1));
        zox_set_parent_non_fragment(world, angle_slots[i], character);
    }
    int2 front_view[2], angled_view[2];
    parts_slot_positions(world, character, angle_slots, 2, int2_single(128), 16, 4, 0, front_view);
    parts_slot_positions(world, character, angle_slots, 2, int2_single(128), 16, 4, M_PI / 2, angled_view);
    zox_tst_check(front_view[0].x < front_view[1].x && angled_view[0].x > angled_view[1].x,
        "the view angle did not rotate the body's projected part positions");

    entity mirrored_slots[3];
    const byte3 mirrored_points[3] = { { 0, 0, 0 }, { 2, 0, 0 }, { 4, 0, 0 } };
    for (byte i = 0; i < 3; i++) {
        mirrored_slots[i] = zox_new();
        zox_add(mirrored_slots[i], Slot);
        zox_setv(mirrored_slots[i], PartPosition, mirrored_points[i]);
        zox_setv(mirrored_slots[i], PartSize, byte3_single(1));
        zox_set_parent_non_fragment(world, mirrored_slots[i], character);
    }
    int2 mirrored[3];
    parts_slot_positions(world, character, mirrored_slots, 3, int2_single(32), 16, 4, 0, mirrored);
    zox_tst_check(mirrored[0].x == -mirrored[2].x && abs(mirrored[1].x) <= 1,
        "collision relaxation moved mirrored limbs unevenly: [%i %i %i]", mirrored[0].x, mirrored[1].x, mirrored[2].x);
    zox_delete(character);
}

void zox_tsts_parts_slot_layout(ecs* world) {
    (void) world;
    zox_tst_add("parts_slot_layout", zox_tst_parts_slot_layout_ready, zox_tst_parts_slot_layout_check, 10);
}
