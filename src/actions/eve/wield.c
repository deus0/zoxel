// a weapon given (fun/wield.c): put in an action bar slot (DataDirty: picked up, given), it's worn on its holder's back
//  (an empty BackSlot it fits) and its skill takes its place on the bar (it has it already: the slot's emptied)
static void actionbar_wield_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity slot = it->entities[i];
        const entity weapon = zox_get_link(world, slot, DataLink);
        const entity skill = wield_skill_of(world, weapon);
        const entity actionbar = zox_get_parent(world, slot);
        const entity character = zox_valid(actionbar) && zox_has(actionbar, Actionbar) ? zox_get_parent(world, actionbar) : 0;
        const entity body = zox_valid(character) ? zox_get_child_by_id(world, character, zox_id(Body)) : 0;
        if (!zox_valid(skill) || !zox_valid(body) || !zox_has(character, BodyDirty)) {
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
        zox_set_link(world, back, DataLink, weapon);
        zox_setv(character, BodyDirty, zox_generate_body_start);
        // its skill once on the bar
        entity slots[zox_children_capacity];
        const uint slots_count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
        byte has = 0;
        for (uint k = 0; k < slots_count && !has; k++) {
            const entity action = zox_get_link(world, slots[k], DataLink);
            has = zox_valid(action) && zox_get_prefab(world, action) == skill;
        }
        zox_set_link(world, slot, DataLink, has ? 0 : spawn_user_skill(world, character, skill));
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
