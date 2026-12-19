// tst: drink_swing, a realm's potion drunk in the hand: its liquid falls in the held jar a sip at a time
//  (items/consumables eve/drink.c, its jar's own model: fun/level.c)
//  - gives the player a potion (the realm's last, ItemDrink), holds it (its glass on the held mesh, see through),
//    hurts its stat and presses it: a drink swing, 3 sips, the stat restored
//  - the held mesh follows its own model, the potion graph run again each sip: its liquid voxels less each sip, none
//    after the last
//  - saves tst/drink_swing.bmp after the second sip (the jar at the mouth, a third left)
//  - run: bash bsh/tst.sh drink_swing
byte zox_tst_drink_stage = 0;
entity zox_tst_drink_item = 0;
entity zox_tst_drink_stat = 0;
byte zox_tst_drink_kind = 255;
byte zox_tst_drink_glass = 0;       // the held mesh's see through child
byte zox_tst_drink_followed = 0;    // the held mesh following its own model
float zox_tst_drink_health = 0;     // the stat after
int zox_tst_drink_liquid[4] = { -1, -1, -1, -1 };   // its own model's liquid voxels after each sip
double zox_tst_drink_at = 0;

// the held jar's own model (a child of the held mesh, its MeshCloneLink's parent), 0 till it has one
static entity zox_tst_drink_own_model(ecs* world, entity held) {
    const entity source = zox_valid(held) ? zox_get_link(world, held, MeshCloneLink) : 0;
    const entity model = zox_valid(source) ? zox_get_parent(world, source) : 0;
    return zox_valid(model) && zox_get_parent(world, model) == held ? model : 0;
}

byte zox_tst_drink_swing_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_held_drink = 1;
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
    const entity held = zox_valid(hand) ? zox_get_child_by_id(world, hand, zox_id(HeldAction)) : 0;
    const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
    zox_tst_progress(zox_tst_drink_stage * 10 + zox_drink_sips);
    if (zox_tst_drink_stage == 0) {
        zox_tst_waiting = "a potion given";
        const entity potion = zox_tst_held_cookie(world, zox_get_link(world, character, RealmLink));
        if (!zox_valid(potion) || !add_item_to_slot_manager(world, actionbar, character, potion, 1)) {
            return 1;   // the checks say so
        }
        zox_tst_drink_stage = 1;
        return 0;
    }
    if (zox_tst_drink_stage == 1) {
        zox_tst_waiting = "the potion held";
        const entity potion = zox_tst_held_cookie(world, zox_get_link(world, character, RealmLink));
        entity slots[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
        for (uint i = 0; i < count; i++) {
            const entity data = zox_get_link(world, slots[i], DataLink);
            if (zox_valid(data) && zox_getp(world, data) == potion) {
                zox_tst_drink_item = data;
                zox_setv(character, ActionIndex, zox_getv(slots[i], ChildIndex));
            }
        }
        zox_tst_head_camera_pitch(world, skeleton, -0.35f);
        if (!zox_valid(held) || !zox_get(held, MeshVertices)->length) {
            return 0;
        }
        zox_tst_drink_glass = zox_valid(zox_get_child_by_id(world, held, zox_id(TransparentMesh)));
        zox_tst_drink_stat = get_user_stat_from_realm(world, character, zox_get_link(world, zox_tst_drink_item, ConsumeStat));
        if (zox_valid(zox_tst_drink_stat)) {
            zox_setv(zox_tst_drink_stat, StatValue, 1);
        }
        // Let each model finish before advancing the real swing-mark system. Keep the empty item until sampled.
        zox_disable(zox_id(swing_mark_system));
        zox_disable(zox_id(quantity_zero_system));
        zox_setv(zox_tst_drink_item, ActivateBegin, zox_dirty_trigger);
        zox_tst_drink_at = zox_current_time;
        zox_tst_drink_stage = 2;
        return 0;
    }
    zox_tst_head_camera_pitch(world, skeleton, -0.35f);
    if (zox_tst_drink_stage == 2) {
        zox_tst_waiting = "the drink swing";
        if (zox_getv(skeleton, SwingStart) >= zox_tst_drink_at && zox_getv(skeleton, SwingAction) == zox_tst_drink_item) {
            zox_tst_drink_kind = zox_getv(skeleton, SwingKind);
            zox_tst_drink_stage = 3;
        }
        return 0;
    }
    if (zox_tst_drink_stage == 5) {
        zox_tst_waiting = "the lowered empty potion to be removed";
        return !zox_valid(zox_tst_drink_item) && !zox_screenshot_request[0];
    }
    zox_tst_waiting = "the sips, the jar's level falling";
    const entity model = zox_tst_drink_own_model(world, held);
    zox_tst_drink_followed |= model != 0;
    if (!zox_valid(model) || zox_has(model, Generating) || zox_screenshot_request[0]) {
        return 0;
    }
    const swing_data* swing = &swings[zox_swing_drink];
    const byte mark = zox_getv(skeleton, SwingMark);
    if (mark == swing->marks_count) {
        zox_enable(zox_id(swing_mark_system));
        zox_enable(zox_id(quantity_zero_system));
        zox_tst_drink_stage = 5;
        return 0;
    }
    if (zox_drink_sips <= 3) {
        zox_tst_drink_liquid[zox_drink_sips] = zox_tst_potion_count(world, model, 2);
    }
    if (zox_valid(zox_tst_drink_stat)) {
        zox_tst_drink_health = zox_getv(zox_tst_drink_stat, StatValue);
    }
    if (zox_tst_drink_stage == 3 && zox_drink_sips == 2 && zox_tst_drink_liquid[2] >= 0) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("drink_swing.bmp"));
        zox_tst_drink_stage = 4;
        return 0;
    }
    const float phase = swing->marks[mark] + 0.001f;
    zox_setv(skeleton, SwingStart, zox_current_time - phase * zox_getv(skeleton, SwingSpeed));
    zox_run(world, zox_id(swing_mark_system));
    return 0;
}

void zox_tst_drink_swing_check(ecs* world) {
    const int* liquid = zox_tst_drink_liquid;
    zox_log("[tst] [metric] drink_swing: kind [%i] sips [%u] glass [%i] followed [%i] liquid [%i %i %i %i] stat [%.1f]",
        zox_tst_drink_kind, zox_drink_sips, zox_tst_drink_glass, zox_tst_drink_followed, liquid[0], liquid[1], liquid[2],
        liquid[3], zox_tst_drink_health);
    zox_tst_check(zox_tst_drink_item, "no potion given to drink");
    zox_tst_check(zox_tst_drink_kind == zox_swing_drink, "the swing isn't drinking [%i]", zox_tst_drink_kind);
    zox_tst_check(zox_drink_sips == 3, "[%u] sips, not 3", zox_drink_sips);
    zox_tst_check(zox_tst_drink_glass, "the held potion has no glass");
    zox_tst_check(zox_tst_drink_followed, "the held mesh never followed its own model");
    zox_tst_check(liquid[0] > liquid[1] && liquid[1] > liquid[2] && liquid[2] > 0 && liquid[3] == 0,
        "the liquid didn't fall each sip [%i %i %i %i]", liquid[0], liquid[1], liquid[2], liquid[3]);
    zox_tst_check(zox_tst_drink_health > 1, "the stat wasn't restored [%.1f]", zox_tst_drink_health);
}

void zox_tsts_drink_swing(ecs* world) {
    zox_tst_add("drink_swing", zox_tst_drink_swing_ready, zox_tst_drink_swing_check, 60);
    zox_tst_set_args("drink_swing", "--window 128x128");
    zox_tst_set_setup("drink_swing", zox_tst_void_setup, 1);
}
