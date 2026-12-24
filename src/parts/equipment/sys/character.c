// its first equip slot with a tag, it or under its slots, depth first
entity get_equip_slot_in_children(ecs *world, entity e, entity id) {
    if (zox_has(e, EquipSlot) && zox_has_id(e, id)) {
        return e;
    }
    entity equip = 0;
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int k = 0; k < it.count && !equip; k++) {
            equip = zox_has(it.entities[k], Slot) ? get_equip_slot_in_children(world, it.entities[k], id) : 0;
        }
    }
    return equip;
}

static inline void add_equip_slots_in_children(ecs* world, entity e, entity id, entity_array_d* found) {
    if (zox_has(e, EquipSlot) && zox_has_id(e, id)) {
        entity_array_d_add(found, e);
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int k = 0; k < it.count; k++) {
            if (zox_has(it.entities[k], Slot)) {
                add_equip_slots_in_children(world, it.entities[k], id, found);
            }
        }
    }
}

// every equip slot with a tag, it or under its slots (a shoe slot on each foot), depth first, as many as it has
//  - the caller disposes it (dispose_entity_array_d)
entity_array_d* get_equip_slots_in_children(ecs* world, entity e, entity id) {
    entity_array_d* found = create_entity_array_d(initial_dynamic_array_size);
    add_equip_slots_in_children(world, e, id, found);
    return found;
}

// gives a character a realm item in each of its body's slots with a tag (a shoe in each ShoeSlot)
byte equip_item(ecs* world, entity character, entity chest_slot, entity slot_tag, entity realm_item) {
    entity_array_d* slots = get_equip_slots_in_children(world, chest_slot, slot_tag);
    if (!slots->size) {
        dispose_entity_array_d(slots);
        zox_loge("No [%s] on character [%s]", zox_get_name(slot_tag), zox_get_name(character));
        return 0;
    }
    if (!zox_valid(realm_item)) {
        dispose_entity_array_d(slots);
        zox_loge("No gear for [%s] on character [%s]", zox_get_name(slot_tag), zox_get_name(character));
        return 0;
    }
    byte placed = 0;
    for (size_t k = 0; k < slots->size; k++) {
        if (!can_place_in_slot(world, slots->data[k], realm_item)) {
            continue;
        }
        zox_set_link(world, slots->data[k], DataLink, spawn_user_item(world, character, realm_item));
        placed = 1;
    }
    dispose_entity_array_d(slots);
    return placed;
}

// gives a character the realm's first item with a tag (Hat, Shirt, Shoes), in each of its body's slots with a tag (HatSlot)
byte equip_realm_item(ecs* world, entity character, entity realm, entity chest_slot, entity slot_tag, entity item_tag) {
    const entity realm_item = zox_get_child_by_id(world, realm, item_tag);
    if (!zox_valid(realm_item)) {
        zox_loge("No [%s] in the realm", zox_get_name(item_tag));
        return 0;
    }
    return equip_item(world, character, chest_slot, slot_tag, realm_item);
}

// a restored character's worn gear (Equipped, saved), put back on its regenerated body's equip slots
//  - its saved stats hold the gear's bonus already: taken off first, the equip observer adds it again
void character_restored_equips_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateCharacter);
    zox_sys_out(BodyDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateCharacter, state);
        zox_sys_o(BodyDirty, dirty);
        if (state->value != zox_dirty_end || !zox_has(e, Loaded)) {     // its worn gear, from its journal
            continue;
        }
        const entity chest_slot = zox_get_child_by_id(world, e, zox_id(Body));
        if (!zox_valid(chest_slot)) {
            continue;
        }
        // a slot it takes is zeroed here: its link is deferred, a second piece doesn't see it taken
        entity_array_d* slots = get_equip_slots_in_children(world, chest_slot, zox_id(EquipSlot));
        byte worn = 0;
        iter children = zox_children(world, e);
        while (zox_children_next(children)) {
            for (int j = 0; j < children.count; j++) {
                const entity item = children.entities[j];
                if (!zox_has(item, Equipped)) {
                    continue;
                }
                // its saved bonus off: worn again the equip observer adds it, else it's taken off (no slot for it)
                add_source_stats(world, e, zox_get_prefab(world, item), -1);
                byte placed = 0;
                for (size_t k = 0; k < slots->size && !placed; k++) {
                    const entity slot = slots->data[k];
                    if (!slot || zox_valid(zox_get_link(world, slot, DataLink)) || !can_place_in_slot(world, slot, item)) {
                        continue;
                    }
                    zox_set_link(world, slot, DataLink, item);
                    slots->data[k] = 0;
                    placed = worn = 1;
                }
                if (!placed) {
                    zox_remove(item, Equipped);
                }
            }
        }
        dispose_entity_array_d(slots);
        if (worn) {
            dirty->value = zox_generate_body_start;
        }
    }
    zox_sys_on_end();
} zoxd_system(character_restored_equips_system);

// NOTE: Has to run after body parts spawn for slots attachment
void character_player_equips_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateCharacter);
    zox_sys_out(BodyDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateCharacter, state);
        zox_sys_o(BodyDirty, dirty);
        if (state->value != zox_dirty_end) {
            continue;
        }
        entity realm = zox_get_link(world, e, RealmLink);
        byte body_updated = 0;
        entity chest_slot = zox_get_child_by_id(
            world,
            e,
            zox_id(Body));
        if (!zox_valid(chest_slot)) {       // no body to dress (a capsule, zeland)
            continue;
        }
        body_updated |= equip_realm_item(world, e, realm, chest_slot, zox_id(HatSlot), zox_id(Hat));
        body_updated |= equip_realm_item(world, e, realm, chest_slot, zox_id(ShirtSlot), zox_id(Shirt));
        body_updated |= equip_realm_item(world, e, realm, chest_slot, zox_id(ShortsSlot), zox_id(Shorts));
        body_updated |= equip_realm_item(world, e, realm, chest_slot, zox_id(ShoeSlot), zox_id(Shoes));
        if (body_updated) {
            dirty->value = zox_generate_body_start;
        }
        // spares in the inventory: the realm's second hat and second shirt (the vest), to swap in
        entity inventory = zox_get_child_by_id(world, e, zox_id(Inventory));
        if (!zox_valid(inventory)) {
            continue;
        }
        entity_array_d* realm_items = zox_children_collect(world, realm, zox_id(Item));
        const entity spares[] = {
            find_slot_type_index(world, realm_items->data, realm_items->size, zox_slot_hat, 1),
            find_slot_type_index(world, realm_items->data, realm_items->size, zox_slot_shirt, 1),
        };
        dispose_entity_array_d(realm_items);
        uint placed = 0;
        for (byte k = 0; k < 2; k++) {
            // the nth empty slot, the links made this frame aren't seen yet
            const entity slot = zox_get_empty_slot_n(world, inventory, placed);
            if (!zox_valid(spares[k]) || !zox_valid(slot)) {
                continue;
            }
            zox_set_link(world, slot, DataLink, spawn_user_item(world, e, spares[k]));
            placed++;
            if (dbg_log) {
                zox_log("Added [%s] to [%s]'s inventory", zox_get_name(spares[k]), zox_get_name(e));
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(character_player_equips_system);
