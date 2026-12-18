// tst: held_sword, a sword worn on the back and drawn by its skill, slash (actions/fun/wield.c, doc/design/items.md)
//  - given (into the action bar): worn on the back, slash in its slot
//  - slash picked: the hand reaches over the shoulder (tst/held_sword/draw.bmp mid draw), used then it waits (the draw's
//    pause, no attack), drawn into the hand (held_sword.bmp, held as held_item's checks)
//  - used again and again: a cut and a stab both come (held_sword/cut.bmp, stab.bmp mid swing), their hits land
//  - punch picked: the sword stays in the hand a moment (put back over the shoulder), then on the back, the hand empty
//  - slash picked again: drawn again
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

// the back slot holding the sword
static entity zox_tst_sword_back(ecs* world, entity character) {
    entity back = 0;
    const entity weapon = wield_weapon(world, character, &back);
    return weapon == zox_tst_sword ? back : 0;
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
    entity back = 0;
    const entity weapon = wield_weapon(world, character, &back);
    if (zox_tst_sword_stage == 2) {
        zox_tst_waiting = "the sword on the back, slash on the action bar";
        if (!zox_valid(weapon)) {
            return 0;
        }
        entity slots[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
        for (uint i = 0; i < count; i++) {
            if (wield_picked(world, weapon, zox_get_link(world, slots[i], DataLink))) {
                zox_tst_sword = weapon;
                zox_tst_sword_slash = zox_getv(slots[i], ChildIndex);
                zox_setv(character, ActionIndex, zox_tst_sword_slash);
                zox_tst_sword_stage = 3;
            }
        }
        return 0;
    }
    if (zox_tst_sword_stage == 3) {
        // reaching for it: used now, nothing; a shot halfway to the shoulder
        zox_tst_waiting = "the hand reaching over the shoulder";
        if (zox_getv(skeleton, SwingKind) != zox_swing_draw || !wield_drawing(world, character)) {
            return 0;
        }
        if (!zox_tst_sword_paused) {
            zox_setv(character, TriggerActionA, zox_dirty_trigger);
            zox_tst_sword_paused = 1;
            return 0;
        }
        if (zox_tst_sword_swing(world, skeleton) >= 0.38f) {
            zox_tst_sword_paused = zox_getv(skeleton, SwingKind) == zox_swing_draw && !zox_has(back, SlotDrawn) ? 2 : 1;
            // seen from behind its right shoulder (its own eyes can't), the camera put back after
            const entity camera = zox_get_link(world, dbg_player, CameraLink);
            const float3 head = float3_add(zox_getv(character, Position3D), (float3) { 0, 0.15f, 0 });
            const float3 eye = float3_add(head, float4_rotate_float3(zox_getv(character, Rotation3D),
                (float3) { -0.4f, 0.2f, 0.6f }));
            zox_set_parent(world, camera, 0);
            zox_setv(camera, Position3D, eye);
            zox_setv(camera, Rotation3D, camera_look_at(eye, head));
            zox_tst_sword_shoot("draw.bmp");
            zox_tst_sword_stage = 4;
        }
        return 0;
    }
    if (zox_tst_sword_stage == 4) {
        zox_tst_waiting = "the sword drawn into the hand";
        const entity camera = zox_get_link(world, dbg_player, CameraLink);
        if (!zox_get_parent(world, camera)) {
            attach_camera_to_character(world, camera, character);
            zox_setv(camera, CameraState, zox_camera_state_first_person);
        }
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
            zox_setv(character, ActionIndex, zox_tst_held_punch_index(world, actionbar));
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
    zox_tst_sword_drawn_again = zox_has(back, SlotDrawn) && zox_tst_sword_in_hand(world, character);
    const entity hand = zox_get_link(world, skeleton, HandBoneLink);
    zox_tst_held_mesh = zox_tst_sword_drawn_again ? zox_get_child_by_id(world, hand, zox_id(HeldAction)) : 0;
    return zox_tst_sword_drawn_again && zox_get(zox_tst_held_mesh, MeshVertices)->length;
}

void zox_tst_held_sword_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_sword), "the sword given wasn't worn on the back with slash on the bar");
    zox_tst_check(zox_tst_sword_paused == 2, "used as it reached for the sword, it attacked or drew it at once");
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
    zox_tst_set_setup("held_sword", zox_tst_void_setup, 1);
}
