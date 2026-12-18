// tst: feet_removed, a body rebuilt without its feet stands on its new parts (sys/bones.c: its rest places the new
//  parts', not the old body's)
//  - a box body (box_body.c) on a fixture character in the void (zox_tst_body_ready), held still, its spine leaned
//    (upright) as a first person or XR one's is, its feet taken off and the body built again (as the parts menu does)
//  - its chest (the root bone, leaned about its rest place: bones/ik/sys/spine.c) rests where its new parts put it:
//    a body without feet lower in it; kept at the old body's place, its legs hung short of its bottom, floating
//  - run: bash bsh/tst.sh feet_removed
const float3 zox_tst_feetr_spot = { 0, 1000, 0 };
byte zox_tst_feetr_stage = 0;
int zox_tst_feetr_frames = 0;
entity zox_tst_feetr_chest = 0;
float zox_tst_feetr_rest[2];      // the chest's rest place (BonePosition), with feet and without
float zox_tst_feetr_float[2];     // its place over its rest (LocalPosition3D above BonePosition), with feet and without

// the chest once its body is built and the spine has its rest place, 0 until then
static entity zox_tst_feetr_built(ecs* world, entity character) {
    const entity skeleton = zox_get_link(world, character, SkeletonLink);
    spine_bones bones;
    if (zox_getv(character, BodyDirty) != zox_generate_body_end || !zox_valid(skeleton) || zox_has(skeleton, SkeletonDirty) ||
        !spine_bones_find(world, skeleton, &bones) || !zox_has(bones.chest, RestPosition3D)) {
        return 0;
    }
    return bones.chest;
}

static void zox_tst_feetr_measure(ecs* world, entity chest, byte i) {
    zox_tst_feetr_rest[i] = zox_getv(chest, BonePosition).y;
    zox_tst_feetr_float[i] = zox_getv(chest, LocalPosition3D).y - zox_tst_feetr_rest[i];
}

byte zox_tst_feet_removed_ready(ecs* world) {
    zox_tst_feetr_frames++;
    zox_tst_progress(zox_tst_feetr_stage * 10000 + zox_tst_feetr_frames);
    if (zox_tst_feetr_stage == 0) {
        if (!zox_tst_world_ready(world)) {
            return 0;
        }
        zox_tst_box_body_add(world, zox_tst_world_realm);
        zox_tst_feetr_stage = 1;
        return 0;
    }
    const entity character = zox_tst_body_ready(world, 0, zox_tst_feetr_spot);
    if (!character) {
        return 0;
    }
    zox_setv(character, Position3D, zox_tst_feetr_spot);
    // its spine leaned (upright), as a first person or XR body's is (bones/ik/sys/spine.c)
    const entity skeleton = zox_get_link(world, character, SkeletonLink);
    if (!zox_has(skeleton, SpineLean)) {
        zox_set(skeleton, SpineLean, { quaternion_identity });
        zox_set(skeleton, HipsShift, { float3_zero });
    }
    if (zox_has(character, Velocity3D)) {
        zox_setv(character, Velocity3D, float3_zero);
    }
    if (zox_tst_feetr_stage == 1) {
        zox_tst_waiting = "the box body built";
        const entity chest = zox_tst_feetr_built(world, character);
        if (!chest) {
            return 0;
        }
        zox_tst_feetr_measure(world, chest, 0);
        zox_tst_feetr_chest = chest;
        entity_array_d* slots = create_entity_array_d(1);
        fetch_slots_body_parts(world, slots, zox_get_child_by_id(world, character, zox_id(Body)));
        byte removed = 0;
        for (int i = 0; i < slots->size; i++) {
            const byte type = zox_getv(slots->data[i], SlotType);
            if ((type == zox_slot_lfoot || type == zox_slot_rfoot) && zox_get_link(world, slots->data[i], DataLink)) {
                zox_set_link(world, slots->data[i], DataLink, 0);
                removed++;
            }
        }
        dispose_entity_array_d(slots);
        zox_tst_check(removed == 2, "took off [%i] feet, wants 2", removed);
        zox_setv(character, BodyDirty, zox_generate_body_start);
        zox_tst_feetr_stage = 2;
        zox_tst_feetr_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the body built again without its feet";
    const entity chest = zox_tst_feetr_built(world, character);
    if (!chest || chest == zox_tst_feetr_chest) {
        zox_tst_feetr_frames = 0;
        return 0;
    }
    // a few frames on its rest place (the spine places it each frame)
    if (zox_tst_feetr_frames < 5) {
        return 0;
    }
    zox_tst_feetr_measure(world, chest, 1);
    zox_tst_feetr_stage = 3;
    return 1;
}

void zox_tst_feet_removed_check(ecs* world) {
    (void) world;
    const float voxel = default_vox_scale / octree_size(body_limb_depth() + 2);
    zox_log("[tst] feet_removed: chest rest [%.4f] then [%.4f], above it [%.4f] then [%.4f]", zox_tst_feetr_rest[0],
        zox_tst_feetr_rest[1], zox_tst_feetr_float[0], zox_tst_feetr_float[1]);
    zox_tst_check(zox_tst_feetr_stage == 3, "stopped at stage [%i]", zox_tst_feetr_stage);
    zox_tst_check(zox_tst_feetr_rest[1] < zox_tst_feetr_rest[0] - voxel, "without feet its chest rests at [%.4f], not under [%.4f]",
        zox_tst_feetr_rest[1], zox_tst_feetr_rest[0]);
    for (byte i = 0; i < 2; i++) {
        zox_tst_check(fabsf(zox_tst_feetr_float[i]) < 0.1f * voxel, "%s its chest is [%.4f] over its rest place, wants 0",
            i ? "without feet" : "with feet", zox_tst_feetr_float[i]);
    }
}
