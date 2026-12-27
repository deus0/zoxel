// tst: held_sword, a sword worn on the back and drawn by its skill, slash (actions/fun/wield.c, doc/design/items.md)
//  - given (into the action bar): worn on the back, slash in its slot
//  - slash picked: the hand reaches over the shoulder, used then it waits (the draw's pause, no attack); at the draw's
//    mark the hand's middle is on the sword's grip on the back (by the arm's reach: any arm's size), shot from behind
//    (held_sword/draw_behind.bmp); drawn into the hand (held_sword.bmp, held as held_item's checks)
//  - used again and again: a cut and a stab both come (held_sword/cut.bmp, stab.bmp mid swing), their hits land
//  - punch picked: the sword stays in the hand a moment (put back over the shoulder), then on the back, the hand empty
//  - slash picked again: drawn again, its mark shot from the side (held_sword/draw_side.bmp)
//  - run: bash bsh/tst.sh held_sword
byte zox_tst_sword_stage = 0;
entity zox_tst_sword = 0;           // the player's sword
byte zox_tst_sword_slash = 0;       // slash's slot
byte zox_tst_sword_paused = 0;      // used as it reached for it: no attack
byte zox_tst_sword_kinds = 0;       // the swings seen, a bit a kind
uint zox_tst_sword_hits = 0;        // melee hits from the first use
byte zox_tst_sword_uses = 0;
double zox_tst_sword_at = 0;
byte zox_tst_sword_held_after = 0;  // punch picked, still in the hand a moment
byte zox_tst_sword_sheathed = 0;    // then on the back, the hand empty
byte zox_tst_sword_drawn_again = 0;
float zox_tst_sword_reach = -1;     // held at the draw's mark, the hand's middle nearest the grip, of the arm's reach
byte zox_tst_sword_shots = 0;
#define zox_tst_sword_draw_time 3   // its draw slowed, seconds: some frames held at the grip

// the hand's middle from the sword's grip on the back (the draw's target: its SwingTarget from the chest), of the
//  arm's reach (shoulder to elbow to wrist)
static float zox_tst_sword_grip_distance(ecs* world, entity skeleton) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    const entity shoulder = zox_get_link(world, skeleton, ShoulderBoneLink);
    ik_arm arm;
    if (!bones || !bones->length || !zox_valid(shoulder) || !ik_arm_find(world, shoulder, &arm)) {
        return -1;
    }
    const entity chest = bones->value[0];
    const float3 grip = float3_add(zox_getv(chest, Position3D), float4_rotate_float3(zox_getv(chest, Rotation3D),
        zox_getv(skeleton, SwingTarget)));
    const entity hand = arm.bones[arm.length - 1];
    const entity elbow = arm.bones[arm.length - 2];
    const float3 middle = float3_add(zox_getv(hand, Position3D), float4_rotate_float3(zox_getv(hand, Rotation3D),
        float3_sub(zox_getv(hand, BoneCentre), zox_getv(hand, BonePosition))));
    const float reach = float3_distance(zox_getv(shoulder, Position3D), zox_getv(elbow, Position3D)) +
        float3_distance(zox_getv(elbow, Position3D), zox_getv(hand, Position3D));
    return reach > 0 ? float3_distance(middle, grip) / reach : -1;
}

// the camera off the head to look at the body from around it (its own eyes can't see its back), put back after
static void zox_tst_sword_view(ecs* world, entity character, float3 from) {
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    const float3 head = float3_add(zox_getv(character, Position3D), (float3) { 0, 0.15f, 0 });
    const float3 eye = float3_add(head, float4_rotate_float3(zox_getv(character, Rotation3D), from));
    zox_set_parent(world, camera, 0);
    zox_setv(camera, Position3D, eye);
    zox_setv(camera, Rotation3D, camera_look_at(eye, head));
}

static void zox_tst_sword_view_end(ecs* world, entity character) {
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    if (!zox_get_parent(world, camera)) {
        attach_camera_to_character(world, camera, character);
        zox_setv(camera, CameraState, zox_camera_state_first_person);
    }
}

// the held slot with the sword
static entity zox_tst_sword_slot(ecs* world, entity character) {
    entity found = 0;
    entity_array_d* slots = wield_slots(world, character);
    for (size_t k = 0; k < slots->size && !found; k++) {
        const entity item = zox_get_link(world, slots->data[k], DataLink);
        found = zox_valid(item) && zox_has(item, Sword) ? slots->data[k] : 0;
    }
    dispose_entity_array_d(slots);
    return found;
}

static byte zox_tst_sword_in_hand(ecs* world, entity character) {
    const entity skeleton = get_skeleton(world, character);
    const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
    return zox_valid(hand) && zox_valid(zox_get_child_by_id(world, hand, zox_id(HeldAction)));
}

// a swing's fraction gone
static float zox_tst_sword_swing(ecs* world, entity skeleton) {
    return (float) ((zox_current_time - zox_getv(skeleton, SwingStart)) / zox_getv(skeleton, SwingSpeed));
}

static void zox_tst_sword_shoot(const char* name) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
}

byte zox_tst_held_sword_ready(ecs* world) {
    zox_tst_held_sword = 1;
    if (!zox_tst_sword_stage) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_sword_stage = 1;
    }
    zox_tst_progress(zox_tst_sword_stage * 100 + zox_tst_sword_uses);
    const entity character = zox_tst_player_character(world);
    const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
    const entity skeleton = get_skeleton(world, character);
    if (zox_screenshot_request[0] || !zox_valid(skeleton)) {
        return 0;
    }
    zox_tst_head_camera_pitch(world, skeleton, -0.35f);
    // the first draw held at the grip before its mark (dat/swings.c: from 0.4, its mark 0.45 rebuilds the body), the
    //  hand's nearest (slowed: a frame under load lands where it eases in or out)
    const float drawn = zox_tst_sword_swing(world, skeleton);
    if (zox_tst_sword_stage == 3 && zox_getv(skeleton, SwingKind) == zox_swing_draw && drawn >= 0.4f && drawn < 0.45f) {
        const float d = zox_tst_sword_grip_distance(world, skeleton);
        zox_tst_sword_reach = zox_tst_sword_reach < 0 || (d >= 0 && d < zox_tst_sword_reach) ? d : zox_tst_sword_reach;
    }
    if (zox_tst_sword_stage == 1) {
        zox_tst_waiting = "a sword given";
        const entity sword = zox_tst_held_cookie(world, zox_get_link(world, character, RealmLink));
        if (!zox_valid(sword) || !add_item_to_slot_manager(world, actionbar, character, sword, 1)) {
            zox_tst_check(0, "no sword to give, or the action bar is full");
            return 1;
        }
        // its melee needs a ray's data (the void player has none: no terrain), a miss
        zox_add(character, RaycastVoxelData);
        zox_tst_sword_stage = 2;
        return 0;
    }
    const entity back = zox_tst_sword_slot(world, character);
    const entity weapon = back ? zox_get_link(world, back, DataLink) : 0;
    if (zox_tst_sword_stage == 2) {
        zox_tst_waiting = "the sword on the back, slash on the action bar";
        if (!zox_valid(weapon)) {
            return 0;
        }
        entity slots[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
        for (uint i = 0; i < count; i++) {
            if (wield_slot(world, character, zox_get_link(world, slots[i], DataLink)) == back) {
                zox_tst_sword = weapon;
                zox_setv(weapon, WarmupTime, zox_tst_sword_draw_time);
                zox_tst_sword_slash = zox_getv(slots[i], ChildIndex);
                zox_setv(character, ActionIndex, zox_tst_sword_slash);
                zox_tst_sword_stage = 3;
            }
        }
        return 0;
    }
    if (zox_tst_sword_stage == 3) {
        // reaching for it: used now, nothing; at its mark the hand on the grip, shot
        zox_tst_waiting = "the hand reaching over the shoulder";
        // drawing (till its mark), then its swing on through the mark (held there)
        if (zox_getv(skeleton, SwingKind) != zox_swing_draw || (!zox_tst_sword_paused && !wield_drawing(world, character))) {
            return 0;
        }
        if (!zox_tst_sword_paused) {
            zox_setv(character, TriggerActionA, zox_dirty_trigger);
            zox_tst_sword_paused = 1;
            return 0;
        }
        if (zox_tst_sword_paused == 1 && zox_tst_sword_swing(world, skeleton) >= 0.38f) {
            zox_tst_sword_paused = zox_getv(skeleton, SwingKind) == zox_swing_draw && !zox_has(back, SlotDrawn) ? 2 : 3;
        }
        // at the grip (held there from 0.4, before its mark at 0.45 rebuilds the body), shot from behind
        if (zox_tst_sword_swing(world, skeleton) >= 0.42f) {
            zox_tst_sword_view(world, character, (float3) { 0.1f, 0.2f, -0.5f });
            zox_tst_sword_shoot("draw_behind.bmp");
            zox_tst_sword_stage = 4;
        }
        return 0;
    }
    if (zox_tst_sword_stage == 4) {
        zox_tst_waiting = "the sword drawn into the hand";
        zox_tst_sword_view_end(world, character);
        if (!zox_has(back, SlotDrawn)) {
            return 0;
        }
        zox_tst_held_stage = 3;
        zox_tst_held_meta = zox_getp(world, weapon);
        zox_tst_sword_stage = 5;
        return 0;
    }
    if (zox_tst_sword_stage == 5) {
        if (!zox_tst_held_shot(world, character, "held_sword.bmp")) {
            return 0;
        }
        zox_tst_sword_hits = zox_melee_hits;
        zox_tst_sword_stage = 6;
        return 0;
    }
    if (zox_tst_sword_stage == 6) {
        // used till both a cut and a stab came, each shot mid swing the first time
        zox_tst_waiting = "slashes: a cut and a stab";
        const byte kind = zox_getv(skeleton, SwingKind);
        const byte swinging = zox_getv(skeleton, SwingAction) != 0 && (kind == zox_swing_cut || kind == zox_swing_stab) &&
            zox_tst_sword_swing(world, skeleton) < 1;
        if (swinging) {
            if (!(zox_tst_sword_kinds & (1 << kind)) && zox_tst_sword_swing(world, skeleton) >= 0.45f) {
                zox_tst_sword_kinds |= 1 << kind;
                zox_tst_sword_shoot(kind == zox_swing_cut ? "cut.bmp" : "stab.bmp");
            }
            return 0;
        }
        if (zox_tst_sword_kinds == ((1 << zox_swing_cut) | (1 << zox_swing_stab)) || zox_tst_sword_uses >= 16) {
            zox_setv(character, ActionIndex, zox_tst_held_punch_index(world, character, actionbar));
            zox_tst_sword_at = zox_current_time;
            zox_tst_sword_stage = 7;
            return 0;
        }
        if (zox_current_time - zox_tst_sword_at > 0.8) {
            zox_setv(character, TriggerActionA, zox_dirty_trigger);
            zox_tst_sword_uses++;
            zox_tst_sword_at = zox_current_time;
        }
        return 0;
    }
    if (zox_tst_sword_stage == 7) {
        // put back over the shoulder: in the hand a moment, then on the back
        zox_tst_waiting = "the sword put back on the back";
        if (zox_current_time - zox_tst_sword_at < 0.15 && zox_tst_sword_in_hand(world, character)) {
            zox_tst_sword_held_after = 1;
        }
        if (!zox_has(back, SlotDrawn) && !zox_tst_sword_in_hand(world, character)) {
            zox_tst_sword_sheathed = 1;
            zox_setv(character, ActionIndex, zox_tst_sword_slash);
            zox_tst_sword_stage = 8;
        }
        return 0;
    }
    zox_tst_waiting = "the sword drawn again";
    if (!zox_tst_sword_shots && zox_getv(skeleton, SwingKind) == zox_swing_draw && zox_tst_sword_swing(world, skeleton) >= 0.41f &&
        zox_tst_sword_swing(world, skeleton) < 0.45f) {
        zox_tst_sword_shots = 1;
        zox_tst_sword_view(world, character, (float3) { -0.55f, 0.2f, 0 });
        zox_tst_sword_shoot("draw_side.bmp");
        return 0;
    }
    if (zox_tst_sword_shots) {
        zox_tst_sword_view_end(world, character);
    }
    zox_tst_sword_drawn_again = zox_has(back, SlotDrawn) && zox_tst_sword_in_hand(world, character);
    const entity hand = zox_get_link(world, skeleton, HandBoneLink);
    zox_tst_held_mesh = zox_tst_sword_drawn_again ? zox_get_child_by_id(world, hand, zox_id(HeldAction)) : 0;
    return zox_tst_sword_drawn_again && zox_get(zox_tst_held_mesh, MeshVertices)->length;
}

void zox_tst_held_sword_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_sword), "the sword given wasn't worn on the back with slash on the bar");
    zox_tst_check(zox_tst_sword_paused == 2, "used as it reached for the sword, it attacked or drew it at once");
    zox_log("[tst] [metric] held_sword at the draw's mark the hand's middle [%.3f] of its reach from the grip",
        zox_tst_sword_reach);
    zox_tst_check(zox_tst_sword_reach >= 0 && zox_tst_sword_reach < 0.15f,
        "at the draw's mark the hand's [%.3f] of its reach from the sword's grip on the back", zox_tst_sword_reach);
    zox_tst_check(zox_tst_sword_kinds & (1 << zox_swing_cut), "[%i] slashes, none cut", zox_tst_sword_uses);
    zox_tst_check(zox_tst_sword_kinds & (1 << zox_swing_stab), "[%i] slashes, none stabbed", zox_tst_sword_uses);
    zox_tst_check(zox_melee_hits > zox_tst_sword_hits, "the slashes landed no hits");
    zox_tst_check(zox_tst_sword_held_after, "punch picked, the sword left the hand at once (no putting back)");
    zox_tst_check(zox_tst_sword_sheathed, "punch picked, the sword wasn't put back on the back");
    zox_tst_check(zox_tst_sword_drawn_again, "slash picked again, the sword wasn't drawn");
    zox_log("[tst] [metric] held_sword [%i] slashes to see a cut and a stab, [%i] hits", zox_tst_sword_uses,
        zox_melee_hits - zox_tst_sword_hits);
    zox_tst_held_item_check(world);
}

void zox_tsts_held_sword(ecs* world) {
    zox_tst_add("held_sword", zox_tst_held_sword_ready, zox_tst_held_sword_check, 120);
    zox_tst_set_args("held_sword", "--window 128x128");
    zox_tst_set_setup("held_sword", zox_tst_void_setup, 1);
}
