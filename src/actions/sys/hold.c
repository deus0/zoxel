// a held item's turn in the (right) hand's rest space: its up (+y) along the thumb (-x), its front (-z) along the
//  fingers (-y), so it's upright in a fist thumb up (bones/ik ik_hand_rest_to_target)
static inline float4 held_item_rotation() {
    return ik_turn_to(float3_up, (float3) { 0, 0, -1 }, (float3) { -1, 0, 0 }, (float3) { 0, -1, 0 });
}

// NOTE: Uses slot index to equip a new action
void active_action_hold_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    // TODO: If item changes?
    float scale = 0.125f;
    float3 hand_position = (float3) {
        0,
        0,
        -scale / 2.0f - 0.01f
    };
    float3 body_position = (float3) {
        -0.125f / 4,
        0.26f,
        0.16f
    };
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ActiveActionDirty);
    zox_sys_in(ActiveAction);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ActiveActionDirty, dirty);
        zox_sys_i(ActiveAction, aaction);
        if (dirty->value != zox_dirty_active) {
            continue;
        }
        // its weapon (fun/wield.c): drawn as its skill's picked, put back as another is (an item: back at once)
        entity back = 0;
        const entity weapon = wield_weapon(world, e, &back);
        byte drawn = zox_valid(weapon) && zox_has(back, SlotDrawn);
        const byte picked = wield_picked(world, weapon, aaction->value);
        const byte item_picked = zox_valid(aaction->value) && zox_has(aaction->value, Item);
        if (zox_valid(weapon) && picked && !drawn && !wield_drawing(world, e)) {
            wield_reach(world, e, weapon, aaction->value);
        } else if (zox_valid(weapon) && !picked && drawn && item_picked) {
            zox_remove(back, SlotDrawn);
            zox_setv(e, BodyDirty, zox_generate_body_start);
            drawn = 0;
        } else if (zox_valid(weapon) && !picked && drawn && !wield_drawing(world, e)) {
            wield_reach(world, e, weapon, weapon);
        }
        // held: the item picked, else its weapon while it's out
        const entity held = item_picked ? aaction->value : drawn ? weapon : 0;
        entity skeleton = zox_get_link(world, e, SkeletonLink);
        if (!zox_valid(skeleton) || !zox_has(skeleton, RaiseShoulder)) {
            continue;
        }
        RaiseShoulder* raise = zox_getm(skeleton, RaiseShoulder);
        byte new_raise = zox_valid(aaction->value);
        if (raise->value != new_raise) {
            raise->value = zox_valid(aaction->value);
            // raise arm if proper action
            if (dbg_log) {
                zox_log("[%s] is Raising their arm for [%s]",
                    zox_getn(e),
                    zox_getn(aaction->value));
            }
        }
        byte spawn_held = zox_valid(held);
        entity hand = zox_get_link(world, skeleton, HandBoneLink);
        entity bone_parent;
        if (zox_valid(hand)) {
            bone_parent = hand;
        } else {
            bone_parent = e;
            zox_logw("Character [%s] Missing Hand",
                zox_getn(e));
        }
        entity e2 = zox_get_child_by_id(
            world,
            bone_parent,
            zox_id(HeldAction));
        if (zox_valid(e2)) {
            if (dbg_log) {
                zox_log("Removing Held Item [%s]",
                    zox_getn(e2));
            }
            zox_delete(e2);
        } else {
            if (dbg_log) {
                zox_log("No HeldAction Model Found on [%s]",
                    zox_getn(e));
            }
        }
        // its guard further out while it holds an item (bones/dat/swings.c swing_guard_held)
        if (spawn_held && !zox_has(skeleton, HoldingItem)) {
            zox_add(skeleton, HoldingItem);
        } else if (!spawn_held && zox_has(skeleton, HoldingItem)) {
            zox_remove(skeleton, HoldingItem);
        }
        if (!spawn_held) {
            continue;
        }
        // TODO: Spawn based on hand bone
        float3 position = zox_valid(hand) ?
            hand_position :
            body_position;
        entity meta = zox_getp(world, held);
        // its model still meshing: held once it is (active_action_restore_system asks again), not a cube for now
        if (!item_mesh_ready(world, meta)) {
            continue;
        }
        // its voxels its holder's body voxels' size (BlockScale), the cubes lined up with the hand's
        const float size = item_held_size(world, meta, zox_has(e, BlockScale) ? zox_getv(e, BlockScale) : 0, scale);
        // in the palm: the hand rests in the anatomical position (its palm +z, its fingers -y, the right thumb -x,
        //  bones/ik ik_hand_rest_to_target), the item upright along the thumb, its front along the fingers, out of
        //  the palm by half its depth (a flat cookie sits closer than a block); it sat out of the hand's back (-z)
        float4 rotation = quaternion_identity;
        if (zox_valid(hand)) {
            rotation = held_item_rotation();
            const float3 turned = float4_rotate_float3(rotation, item_mesh_size(world, meta, size));
            position = (float3) { 0, 0, fabsf(turned.z) / 2.0f + 0.01f };
            // its voxels' middle on the hand (a model needn't fill its grid), moved by its own offset (a sword's grip)
            position = float3_add(position, float4_rotate_float3(rotation, item_mesh_held_offset(world, meta, size)));
            // in the hand, not at its pivot: the bone sits at its joint (the wrist), its part's middle off it (at
            //  rest, so in the bone's own space), the item was on the wrist
            if (zox_has(hand, BoneCentre) && zox_has(hand, BonePosition)) {
                position = float3_add(position, float3_sub(zox_getv(hand, BoneCentre), zox_getv(hand, BonePosition)));
            }
        }
        // entity texture = zox_get_link(world, aaction->value, TextureLink);
        entity mesh = spawn_item_mesh(world, bone_parent, meta, size);
        /*if (zox_valid(texture)) {
            e2 = spawn_cube_textured(
                world,
                prefab_cube_textured,
                texture,
                float3_zero,
                scale);
        } else {
            e2 = spawn_cube(
                world,
                prefab_cube,
                float3_zero,
                scale);
        }
        zox_set_parent(world, e2, bone_parent);*/
        if (mesh) {
            zox_add(mesh, HeldAction);
            zox_setv(mesh, LocalPosition3D, position);
            zox_setv(mesh, LocalRotation3D, rotation);
            // zox_setv(mesh, LocalScale1, scale);
            zox_add(mesh, DisableParentScale);
        }
        if (dbg_log) {
            zox_log("[%s] has Spawned Held Item [%s] at [%fx%fx%f]",
                zox_getn(e),
                zox_getn(aaction->value),
                position.x,
                position.y,
                position.z);
        }
    }
    zox_sys_on_end();
} zoxd_system(active_action_hold_system);

// the held item (or drawn weapon) is a child of the hand bone, so rebuilding the body's bones (parts changing) deletes
//  it: hold it again when the hand has none (the skeleton is there and its hand bone is made)
void active_action_restore_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ActiveAction);
    zox_sys_out(ActiveActionDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ActiveAction, aaction);
        zox_sys_o(ActiveActionDirty, dirty);
        entity back = 0;
        const entity weapon = wield_weapon(world, e, &back);
        const byte drawn = zox_valid(weapon) && zox_has(back, SlotDrawn);
        if (dirty->value || ((!zox_valid(aaction->value) || !zox_has(aaction->value, Item)) && !drawn)) {
            continue;
        }
        entity skeleton = zox_get_link(world, e, SkeletonLink);
        if (!zox_valid(skeleton)) {
            continue;
        }
        entity hand = zox_get_link(world, skeleton, HandBoneLink);
        if (!zox_valid(hand) ||
            zox_valid(zox_get_child_by_id(world, hand, zox_id(HeldAction))))
        {
            continue;
        }
        dirty->value = zox_dirty_trigger;
    }
    zox_sys_on_end();
} zoxd_system(active_action_restore_system);
