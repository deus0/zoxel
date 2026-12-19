void part_item_attachment(ecs* world, entity item, byte anchor, int3 offset) {
    zox_setv(item, SlotAnchor, anchor);
    zox_setv(item, PartOffset, offset);
}

void part_item_attachment_type(ecs* world, entity item, byte type) {
    if (type == zox_slot_hat) {
        part_item_attachment(world, item, body_anchor_top, (int3) { 0, -octree_size(body_limb_depth()) / 5, 0 });
    } else if (type == zox_slot_shorts) {
        part_item_attachment(world, item, body_anchor_over, (int3) { 0, -gear_blueprint_to_body(zox_shorts_leg), 0 });
    } else {
        part_item_attachment(world, item, type == zox_slot_core ? body_anchor_core :
            type == zox_slot_head ? body_anchor_top : body_anchor_over, int3_zero);
    }
}

entity spawn_part_slot_definition(ecs* world, entity part, entity expected, byte type, byte anchor, int3 offset, byte gear, byte side) {
    const entity e = spawn_attach_slot(world, part, anchor);
    zox_make_prefab(e);
    zox_add(e, PartSlot);
    zox_setv(e, SlotType, type);
    zox_setv(e, PartOffset, offset);
    zox_setv(e, PartSide, side);
    if (type < slot_names_length) {
        set_TooltipText(world, e, slot_names[type]);
    }
    if (gear) {
        zox_add(e, EquipSlot);
    } else {
        zox_add(e, BodySlot);
    }
    if (zox_valid(expected)) {
        zox_link(world, e, PartDefinitionLink, expected);
    }
    return e;
}

static inline byte part_slot_side(byte type) {
    if ((type >= zox_slot_lshoulder && type <= zox_slot_lhand) || (type >= zox_slot_lthigh && type <= zox_slot_lfoot)) {
        return part_side_left;
    }
    if ((type >= zox_slot_rshoulder && type <= zox_slot_rhand) || (type >= zox_slot_rthigh && type <= zox_slot_rfoot)) {
        return part_side_right;
    }
    return part_side_any;
}

entity spawn_part_slot(ecs* world, entity parent, entity definition) {
    const entity e = zox_ins(world, definition);
    zox_set_unique_name(e, "part_slot");
    zox_set_parent_non_fragment(world, e, parent);
    if (!zox_get_link(world, e, PartDefinitionLink)) {
        const entity character = zox_get_parent_by_id(world, e, zox_id(Character3));
        const entity realm = zox_valid(character) ? zox_get_link(world, character, RealmLink) : 0;
        if (zox_valid(realm)) {
            entity_array_d* items = zox_children_collect(world, realm, zox_id(Item));
            const entity expected = find_slot_type(world, items->data, items->size, zox_getv(e, SlotType));
            dispose_entity_array_d(items);
            if (zox_valid(expected)) {
                zox_link(world, e, PartDefinitionLink, expected);
            }
        }
    }
    return e;
}

static byte part_slot_same_attachment(ecs* world, entity child, entity definition) {
    return zox_has(child, PartSlot) && zox_getv(child, SlotType) == zox_getv(definition, SlotType) &&
        zox_getv(child, PartSide) == zox_getv(definition, PartSide) &&
        zox_getv(child, SlotAnchor) == zox_getv(definition, SlotAnchor);
}

static entity part_slot_find(ecs* world, entity parent, entity definition) {
    iter children = zox_children(world, parent);
    while (zox_children_next(children)) {
        for (int j = 0; j < children.count; j++) {
            const entity child = children.entities[j];
            if (zox_get_prefab(world, child) == definition || part_slot_same_attachment(world, child, definition)) {
                return child;
            }
        }
    }
    return 0;
}

entity spawn_part_slot_child(ecs* world, entity parent, entity item, byte type) {
    entity source = zox_valid(item) ? zox_get_link(world, item, PartDefinitionLink) : 0;
    if (!zox_valid(source)) {
        source = zox_valid(item) ? zox_get_prefab(world, item) : 0;
    }
    const entity sources[2] = { source, item };
    for (byte s = 0; s < 2; s++) {
        if (!zox_valid(sources[s])) {
            continue;
        }
        iter definitions = zox_children(world, sources[s]);
        while (zox_children_next(definitions)) {
            for (int i = 0; i < definitions.count; i++) {
                const entity definition = definitions.entities[i];
                if (zox_has(definition, PartSlot) && zox_getv(definition, SlotType) == type) {
                    const entity existing = part_slot_find(world, parent, definition);
                    return zox_valid(existing) ? existing : spawn_part_slot(world, parent, definition);
                }
            }
        }
    }
    const entity linked = zox_valid(item) ? zox_get_link(world, item, PartDefinitionLink) : 0;
    zox_loge("Part [%s:%i] has no definition for slot [%i] (%i item children, %i source children, linked [%i] with %i children, %i definitions)",
        zox_getn(item), item, type, zox_get_children_count(world, item), zox_get_children_count(world, source), linked,
        zox_get_children_count(world, linked), zox_count_types(PartSlot));
    return 0;
}

static byte part_slot_spawn_from(ecs* world, entity slot, entity source, byte side, byte gear_only) {
    if (!zox_valid(source)) {
        return 0;
    }
    byte spawned = 0;
    iter definitions = zox_children(world, source);
    while (zox_children_next(definitions)) {
        for (int i = 0; i < definitions.count; i++) {
            const entity definition = definitions.entities[i];
            if (!zox_has(definition, PartSlot) || (gear_only && !zox_has(definition, EquipSlot))) {
                continue;
            }
            const byte wanted = zox_getv(definition, PartSide);
            if (wanted != part_side_any && wanted != side) {
                continue;
            }
            const byte exists = zox_valid(part_slot_find(world, slot, definition));
            if (!exists) {
                spawn_part_slot(world, slot, definition);
                spawned++;
            }
        }
    }
    return spawned;
}

static int part_slot_definition_count(ecs* world, entity source) {
    int count = 0;
    iter children = zox_children(world, source);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            count += zox_has(children.entities[i], PartSlot);
        }
    }
    return count;
}

byte part_slot_spawn_children(ecs* world, entity slot, entity item) {
    entity source = zox_get_link(world, item, PartDefinitionLink);
    if (!zox_valid(source)) {
        source = zox_get_prefab(world, item);
    }
    const byte side = part_slot_side(zox_getv(slot, SlotType));
    byte spawned = part_slot_spawn_from(world, slot, source, side, 0);
    if (source != item && !part_slot_definition_count(world, source)) {
        spawned += part_slot_spawn_from(world, slot, item, side, 0);
    }
    return spawned;
}

// a part's gear slots (its EquipSlot definitions, the game's data) on the slot it's attached to, those for its side
//  - side given: a slot spawned this frame has no SlotType to read yet
byte part_slot_spawn_gear(ecs* world, entity slot, entity part, byte side) {
    return part_slot_spawn_from(world, slot, part, side, 1);
}

byte part_slot_remove_children(ecs* world, entity slot) {
    byte removed = 0;
    iter children = zox_children(world, slot);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (zox_has(children.entities[i], Slot)) {
                removed += part_slot_remove_children(world, children.entities[i]);
                zox_delete(children.entities[i]);
                removed++;
            }
        }
    }
    return removed;
}

static inline void part_slot_structure_dirty(ecs* world, entity slot) {
    const entity character = zox_get_parent_by_id(world, slot, zox_id(Character3));
    if (zox_valid(character)) {
        zox_add(character, PartsDirty);
    }
}

void part_slot_data_changed(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity character = zox_get_parent_by_id(world, e, zox_id(Character3));
        if (zox_valid(character) && zox_has(character, GenerateCharacter) &&
            zox_getv(character, GenerateCharacter) == zox_dirty_active)
        {
            continue;
        }
        const entity item = zox_get_link(world, e, DataLink);
        if (zox_valid(item) && part_slot_spawn_children(world, e, item)) {
            part_slot_structure_dirty(world, e);
        }
    }
}

void part_slot_data_removed(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (part_slot_remove_children(world, e)) {
            part_slot_structure_dirty(world, e);
        }
    }
}
