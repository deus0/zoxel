// A fixture: a body of box parts, no game: a chest, a head on it, hips under it, thighs, calves and feet, each a box
//  model filled here; their slots defined as a game's body data defines them (spawn_part_slot_definition)
//  - zox_tst_box_body_add puts them in a realm (i.e. world_only.c's) before a character spawns in it
//    (zox_tst_body_ready): its body is built from them (character_body_spawn_system), a skeleton of their bones
//  - the chest has head, hips and shoulder slots (no shoulders: no arms), the hips a thigh slot a side

// a body part item, a box of voxels (a body voxel each) its model
static entity zox_tst_box_part(ecs* world, entity realm, const char* name, byte type, int3 size) {
    const byte depth = body_limb_depth() + 1;
    ModelLods lods = { 0 };
    const entity model = spawn_vox_lods(world, realm, name, depth, &lods);
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    for (int x = 0; x < size.x; x++)
    for (int y = 0; y < size.y; y++)
    for (int z = 0; z < size.z; z++) {
        set_VoxelNode(voxels, depth, (byte3) { x, y, z }, 1);
    }
    zox_setv(model, ChunkSize, size);
    ColorRGBs* colors = zox_getm(model, ColorRGBs);
    resize_ColorRGBs(colors, 1);
    colors->value[0] = (color_rgb) { 200, 150, 120 };
    const entity item = spawn_realm_item2(world, prefab_item, name);
    zox_set_parent(world, item, realm);
    zox_add(item, BodyPart);
    zox_set_link(world, item, ModelLink, model);
    zox_setv(item, SlotType, type);
    zox_setv(item, MaxRenderDepth, depth);
    return item;
}

// a body slot definition on a part, for each side its type and offset
static void zox_tst_box_slots(ecs* world, entity part, byte left, byte right, byte anchor, int3 offset) {
    spawn_part_slot_definition(world, part, 0, left, anchor, offset, 0, part_side_left);
    spawn_part_slot_definition(world, part, 0, right, anchor, (int3) { -offset.x, offset.y, offset.z }, 0, part_side_right);
}

void zox_tst_box_body_add(ecs* world, entity realm) {
    const int l = octree_size(body_limb_depth());
    const entity chest = zox_tst_box_part(world, realm, "box chest", zox_slot_core, (int3) { l / 2, l / 2, l / 3 });
    spawn_part_slot_definition(world, chest, 0, zox_slot_head, body_anchor_top, int3_zero, 0, part_side_any);
    spawn_part_slot_definition(world, chest, 0, zox_slot_hips, body_anchor_bottom, int3_zero, 0, part_side_any);
    spawn_part_slot_definition(world, chest, 0, zox_slot_lshoulder, body_anchor_left, int3_zero, 0, part_side_left);
    spawn_part_slot_definition(world, chest, 0, zox_slot_rshoulder, body_anchor_right, int3_zero, 0, part_side_right);
    zox_add(zox_tst_box_part(world, realm, "box head", zox_slot_head, (int3) { l / 3, l / 3, l / 3 }), Head);
    const entity hips = zox_tst_box_part(world, realm, "box hips", zox_slot_hips, (int3) { l / 2, l / 4, l / 3 });
    zox_tst_box_slots(world, hips, zox_slot_lthigh, zox_slot_rthigh, body_anchor_bottom, (int3) { l / 8, 0, 0 });
    const entity thigh = zox_tst_box_part(world, realm, "box thigh", zox_slot_lthigh, (int3) { l / 4, l / 2, l / 4 });
    zox_tst_box_slots(world, thigh, zox_slot_lcalf, zox_slot_rcalf, body_anchor_bottom, int3_zero);
    const entity calf = zox_tst_box_part(world, realm, "box calf", zox_slot_lcalf, (int3) { l / 4, l / 2, l / 4 });
    zox_tst_box_slots(world, calf, zox_slot_lfoot, zox_slot_rfoot, body_anchor_bottom, int3_zero);
    zox_tst_box_part(world, realm, "box foot", zox_slot_lfoot, (int3) { l / 4, l / 8, l / 3 });
}
