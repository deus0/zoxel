// a weapon given (fun/wield.c): put in an action bar slot (DataDirty: picked up, given), it's worn on its holder's back
//  (an empty BackSlot it fits) and its skill takes its place on the bar (known already: the slot's emptied)
//  - one its wearer took off (TakenOff) stays where they put it
static void actionbar_wield_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity slot = it->entities[i];
        const entity weapon = zox_get_link(world, slot, DataLink);
        const entity skill = wield_skill_of(world, weapon);
        const entity actionbar = zox_get_parent(world, slot);
        const entity character = zox_valid(actionbar) && zox_has(actionbar, Actionbar) ? zox_get_parent(world, actionbar) : 0;
        const entity body = zox_valid(character) ? zox_get_child_by_id(world, character, zox_id(Body)) : 0;
        if (!zox_valid(skill) || !zox_valid(body) || !zox_has(character, BodyDirty) || zox_has(weapon, TakenOff)) {
            continue;
        }
        entity_array_d* backs = get_equip_slots_in_children(world, body, zox_id(BackSlot));
        entity back = 0;
        for (size_t b = 0; b < backs->size && !back; b++) {
            back = !zox_valid(zox_get_link(world, backs->data[b], DataLink)) && can_place_in_slot(world, backs->data[b], weapon) ?
                backs->data[b] : 0;
        }
        dispose_entity_array_d(backs);
        if (!back) {
            continue;   // nowhere to wear it: kept on the bar
        }
        // first, so it's known as the back's changed (back_wield_event)
        zox_set_link(world, slot, DataLink, character_knows(world, character, skill) ? 0 : spawn_user_skill(world, character, skill));
        zox_set_link(world, back, DataLink, weapon);
        zox_add(back, DataDirty);
        zox_setv(character, BodyDirty, zox_generate_body_start);
    }
}

// a back slot changed (DataDirty): a weapon worn gives its skill if it isn't known, one taken off while drawn leaves
//  the hand
static void back_wield_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity back = it->entities[i];
        const entity body = zox_get_parent_by_id(world, back, zox_id(Body));
        const entity character = zox_valid(body) ? zox_get_parent(world, body) : 0;
        if (!zox_valid(character) || !zox_has(character, ActiveAction)) {
            continue;
        }
        const entity skill = wield_skill_of(world, zox_get_link(world, back, DataLink));
        if (zox_valid(skill)) {
            give_skill(world, character, skill);
        }
        if (zox_has(back, SlotDrawn)) {
            zox_remove(back, SlotDrawn);
            zox_setv(character, ActiveActionDirty, zox_dirty_trigger);  // let go, or the new one drawn (sys/hold.c)
        }
    }
}

// a draw's mark (zox_swing_draw, its hand at the back's hilt): the weapon taken into the hand if its skill's still
//  picked, put back on the back if it isn't (picked again on the way, it stays)
static void wield_mark_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SwingMark);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SwingMark, mark);
        if (mark->value != 1 || zox_getv(e, SwingKind) != zox_swing_draw) {
            continue;
        }
        const entity character = zox_get_parent(world, e);
        if (!zox_valid(character) || !zox_has(character, ActiveAction)) {
            continue;
        }
        entity back = 0;
        const entity weapon = wield_weapon(world, character, &back);
        const byte picked = wield_picked(world, weapon, zox_getv(character, ActiveAction));
        const byte drawn = zox_valid(weapon) && zox_has(back, SlotDrawn);
        if (!zox_valid(weapon) || picked == drawn) {
            continue;
        }
        if (picked) {
            zox_add(back, SlotDrawn);
        } else {
            zox_remove(back, SlotDrawn);
        }
        zox_setv(character, BodyDirty, zox_generate_body_start);
        zox_setv(character, ActiveActionDirty, zox_dirty_trigger);  // held, or let go (sys/hold.c)
    }
}
