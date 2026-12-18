// tst: held_item, a vox item (a cookie) held in the hand sits in it: its mesh centred on the hand bone
//  - gives the player a cookie, selects it, the held mesh (HeldAction on the hand bone) spawns
//  - its vertices' middle, scaled, is near its origin (its model's voxels centred, not its grid), a sword's moved by
//      its grip (ItemOffset); its voxels the body's voxels' size (a block 0.125 across)
//  - the player's body in the void (zox_tst_void_setup): the hand and what it holds, no terrain
//  - saves tst/held_item.bmp, the hand in first person (--nohud from tst.sh), once its mesh is built and the arm raised
//  - held_block: a block item, to compare (tst/held_block.bmp); held_sword: a realm's sword (tst/held_sword.bmp),
//      given while punching (worn on the back at once), picked (to the hand), used (it swings
//      the arm, tst/held_sword_swing.bmp mid swing), punch picked (back on the back), picked again (in the hand)
//  - run: bash bsh/tst.sh held_item
byte zox_tst_held_stage = 0;
entity zox_tst_held_mesh = 0;
entity zox_tst_held_used = 0;   // held_sword: the sword used
byte zox_tst_held_swung = 0;    // it swung the arm
byte zox_tst_held_back = 0;     // punch picked, it was worn on the back
byte zox_tst_held_given = 0;    // given while punching, it was worn on the back
byte zox_tst_held_index = 0;

// the character's sword on its back (BackSlot's), 0 none
static entity zox_tst_held_on_back(ecs* world, entity character) {
    const entity body = zox_get_child_by_id(world, character, zox_id(Body));
    entity back = 0;
    if (zox_valid(body)) {
        get_equip_slots_in_children(world, body, zox_id(BackSlot), &back, 1);
    }
    return zox_valid(back) ? zox_get_link(world, back, DataLink) : 0;
}

// its action bar's punch slot's index
static byte zox_tst_held_punch_index(ecs* world, entity actionbar) {
    entity slots[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        const entity data = zox_get_link(world, slots[i], DataLink);
        if (zox_valid(data) && zox_getp(world, data) == meta_skill_punch) {
            return zox_getv(slots[i], ChildIndex);
        }
    }
    return 0;
}

byte zox_tst_held_item_ready(ecs* world) {
    if (!zox_tst_held_stage) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_held_stage = 1;
    }
    zox_tst_progress(zox_tst_held_stage);
    const entity character = zox_tst_player_character(world);
    const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
    if (zox_tst_held_stage == 1) {
        zox_tst_waiting = "a cookie in the actionbar";
        const entity cookie = zox_tst_held_cookie(world, zox_get_link(world, character, RealmLink));
        if (!zox_valid(cookie) || !add_item_to_slot_manager(world, actionbar, character, cookie, 1)) {
            zox_tst_check(0, "no cookie to give, or the actionbar is full");
            return 1;
        }
        zox_tst_held_stage = 2;
        return 0;
    }
    if (zox_tst_held_stage == 2) {
        // held_sword: punch selected as it's given, it goes on the back first (not at the next pick)
        if (zox_tst_held_sword && !zox_tst_held_given) {
            zox_tst_waiting = "the sword given while punching worn on the back";
            if (zox_getv(character, ActionIndex) != zox_tst_held_punch_index(world, actionbar)) {
                zox_tst_check(0, "punch isn't selected at the start");
                return 1;
            }
            zox_tst_held_given = zox_valid(zox_tst_held_on_back(world, character));
            return 0;
        }
        // select its slot
        zox_tst_waiting = "the cookie selected";
        const entity cookie = zox_tst_held_cookie(world, zox_get_link(world, character, RealmLink));
        entity slots[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
        for (uint i = 0; i < count; i++) {
            const entity data = zox_get_link(world, slots[i], DataLink);
            if (zox_valid(data) && zox_getp(world, data) == cookie) {
                zox_setv(character, ActionIndex, zox_getv(slots[i], ChildIndex));
                zox_tst_held_stage = 3;
            }
        }
        return 0;
    }
    // look a little down at the hand
    const entity skeleton = get_skeleton(world, character);
    zox_tst_head_camera_pitch(world, skeleton, -0.35f);
    const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
    zox_tst_held_mesh = zox_valid(hand) ? zox_get_child_by_id(world, hand, zox_id(HeldAction)) : 0;
    zox_tst_waiting = "the held cookie: its mesh on the hand, the arm raised";
    if (zox_tst_held_stage == 3) {
        // its mesh built and the arm raised to hold it (IKWeight, as held_view), not 2 seconds
        const entity shoulder = zox_valid(skeleton) ? zox_get_link(world, skeleton, ShoulderBoneLink) : 0;
        const float weight = zox_valid(shoulder) && zox_has(shoulder, IKWeight) ? zox_getv(shoulder, IKWeight) : 0;
        if (!zox_valid(zox_tst_held_mesh) || !zox_has(zox_tst_held_mesh, MeshVertices) ||
            !zox_get(zox_tst_held_mesh, MeshVertices)->length || weight < 0.999f) {
            return 0;
        }
        // on the gpu and drawn a few frames (shot as it spawned: its buffers not made yet, the hand empty)
        static int drawn = 0;
        drawn = zox_getv(zox_tst_held_mesh, MeshGPULink).x && !zox_has(zox_tst_held_mesh, Initialize) ? drawn + 1 : 0;
        if (drawn < 3) {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(zox_tst_held_sword ? "held_sword.bmp" :
            zox_tst_held_block ? "held_block.bmp" : "held_item.bmp"));
        zox_tst_held_stage = 4;
        return 0;
    }
    if (!zox_tst_held_sword || zox_tst_held_stage == 4) {
        if (zox_tst_held_sword && !zox_screenshot_request[0]) {
            zox_tst_held_stage = 5;
        }
        return !zox_tst_held_sword && !zox_screenshot_request[0];
    }
    // held_sword: used, it swings; then another action picked, it's worn on the back
    const entity sword = zox_getv(character, ActiveAction);
    zox_tst_waiting = "the sword swung, then worn on the back";
    if (zox_tst_held_stage == 5) {
        zox_tst_held_used = sword;
        zox_setv(sword, ActivateBegin, zox_dirty_trigger);
        zox_tst_held_stage = 6;
        return 0;
    }
    if (zox_tst_held_stage == 6) {
        if (zox_valid(skeleton) && zox_getv(skeleton, SwingAction) == zox_tst_held_used) {
            zox_tst_held_swung = 1;
            // a screenshot mid swing (tst/held_sword_swing.bmp), to look at
            if (zox_current_time - zox_getv(skeleton, SwingStart) < 0.4f * zox_getv(skeleton, SwingSpeed) ||
                zox_screenshot_request[0]) {
                return 0;
            }
            static byte shot = 0;
            if (!shot) {
                shot = 1;
                snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("held_sword_swing.bmp"));
                return 0;
            }
            zox_tst_held_index = zox_getv(character, ActionIndex);
            zox_setv(character, ActionIndex, zox_tst_held_punch_index(world, actionbar));
            zox_tst_held_stage = 7;
        }
        return 0;
    }
    const entity worn = zox_tst_held_on_back(world, character);
    if (zox_tst_held_stage == 7) {
        // on the back, then picked again: to the hand
        if (worn == zox_tst_held_used) {
            zox_tst_held_back = 1;
            zox_setv(character, ActionIndex, zox_tst_held_index);
            zox_tst_held_stage = 8;
        }
        return 0;
    }
    return !worn && zox_valid(zox_tst_held_mesh) && zox_get(zox_tst_held_mesh, MeshVertices)->length;
}

// held_sword: a realm's sword, held as any item is
byte zox_tst_held_sword_ready(ecs* world) {
    zox_tst_held_sword = 1;
    return zox_tst_held_item_ready(world);
}

byte zox_tst_held_block_ready(ecs* world) {
    zox_tst_held_block = 1;
    return zox_tst_held_item_ready(world);
}

void zox_tst_held_item_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_held_mesh), "no held item on the hand");
    if (!zox_valid(zox_tst_held_mesh)) {
        return;
    }
    // its vertices' middle, scaled to the hand: where the cookie is from the hand bone
    const MeshVertices* vertices = zox_get(zox_tst_held_mesh, MeshVertices);
    float3 low = float3_single(1000000), high = float3_single(-1000000);
    for (int i = 0; i < vertices->length; i++) {
        low = (float3) { fminf(low.x, vertices->value[i].x), fminf(low.y, vertices->value[i].y), fminf(low.z, vertices->value[i].z) };
        high = (float3) { fmaxf(high.x, vertices->value[i].x), fmaxf(high.y, vertices->value[i].y), fmaxf(high.z, vertices->value[i].z) };
    }
    const float scale = zox_getv(zox_tst_held_mesh, LocalScale1);
    // in the hand's space: turned as it's held (upright along the thumb, actions/sys/hold.c)
    const float4 turn = zox_getv(zox_tst_held_mesh, LocalRotation3D);
    const float3 middle = float4_rotate_float3(turn, float3_scale(float3_mid(low, high), scale));
    const float3 turned = float4_rotate_float3(turn, float3_scale(float3_sub(high, low), scale));
    const float3 size = { fabsf(turned.x), fabsf(turned.y), fabsf(turned.z) };
    // where its voxels' middle is from the hand: centred across it, out of its palm by half its depth
    // from the hand's middle, not its bone's pivot (the wrist since bones sit at joints: it was on the wrist)
    const entity hand = zox_get_parent(world, zox_tst_held_mesh);
    const float3 local = zox_getv(zox_tst_held_mesh, LocalPosition3D);
    const float3 pivot_off = zox_valid(hand) && zox_has(hand, BoneCentre) ?
        float3_sub(zox_getv(hand, BoneCentre), zox_getv(hand, BonePosition)) : float3_zero;
    zox_log("[tst] the hand's middle is [%.3f %.3f %.3f] from its pivot", pivot_off.x, pivot_off.y, pivot_off.z);
    // held by its grip (its ItemOffset, a sword's): its middle that far along it from the hand (tst held_grip)
    const entity meta = zox_getp(world, zox_getv(zox_tst_player_character(world), ActiveAction));
    const float3 grip = float4_rotate_float3(turn, float3_sub(item_mesh_held_offset(world, meta, 1),
        item_mesh_offset(world, meta, 1)));
    const float3 centre = float3_sub(float3_sub(float3_add(middle, local), pivot_off),
        float3_scale(grip, scale / item_mesh_scale(world, meta, 1)));
    const float off = sqrtf(centre.x * centre.x + centre.y * centre.y);
    const float out = centre.z - size.z / 2;   // out of the palm (+z, the hand's anatomical front)
    zox_log("[tst] [metric] held_item its middle [%.3f %.3f %.3f] from the hand, [%.3f] off centre, [%.3f] out of it, size [%.3f %.3f %.3f]",
        centre.x, centre.y, centre.z, off, out, size.x, size.y, size.z);
    zox_tst_check(vertices->length, "the held item has no mesh");
    if (zox_tst_held_sword) {
        zox_tst_check(zox_tst_held_swung, "the sword used didn't swing the arm");
        zox_tst_check(zox_tst_held_given, "given while punching, the sword wasn't worn on the back");
        zox_tst_check(zox_tst_held_back, "punch picked, the sword wasn't worn on the back");
    }
    zox_tst_check(off < 0.01f, "the held item's middle is [%.3f] off the hand's centre", off);
    // sized from its voxels, its mesh (a lower detail one) rounds up a voxel or so: into the palm by under one
    const entity model = zox_get_link(world, meta, ModelLink);
    const float body_voxel = zox_getv(zox_tst_player_character(world), BlockScale);
    zox_tst_check(out > -body_voxel && out < 0.03f, "the held item is [%.3f] out of the hand, not just in front of it", out);
    if (zox_tst_held_block) {
        zox_tst_check(fabsf(float_max(size.x, float_max(size.y, size.z)) - 0.125f) < 0.01f,
            "the held block's biggest side is [%.3f], not 0.125", float_max(size.x, float_max(size.y, size.z)));
    } else {
        // its voxels its holder's body voxels' size, the cubes lined up
        const float voxel = zox_valid(model) ? zox_getv(model, BlockScale) * scale : 0;
        zox_tst_check(fabsf(voxel - body_voxel) < 0.0001f, "the held item's voxels are [%.4f], not its body's [%.4f]",
            voxel, body_voxel);
    }
}

void zox_tsts_held_item(ecs* world) {
    zox_tst_add("held_item", zox_tst_held_item_ready, zox_tst_held_item_check, 120);
    zox_tst_set_setup("held_item", zox_tst_void_setup, 1);     // the body alone: no terrain to hold it over
    zox_tst_add("held_block", zox_tst_held_block_ready, zox_tst_held_item_check, 120);
    zox_tst_set_setup("held_block", zox_tst_void_setup, 1);
    zox_tst_add("held_sword", zox_tst_held_sword_ready, zox_tst_held_item_check, 120);
    zox_tst_set_setup("held_sword", zox_tst_void_setup, 1);

}
