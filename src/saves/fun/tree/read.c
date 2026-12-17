static byte save_tree_read_fields(ecs* world, save_tree_cursor* cursor, entity member, byte links) {
    for (;;) {
        const byte* operation = save_tree_take(cursor, 1);
        if (!operation) return 0;
        if (*operation == save_tree_end) return 1;
        entity definition;
        if (!save_tree_take_path(world, cursor, &definition) || !definition ||
            definition == zox_id(ID) || !zox_has(definition, Saved)) return 0;
        if (*operation == save_tree_link) {
            ulong id;
            if (!zox_has(definition, SavedLink) || !save_tree_take_id(cursor, &id) || !id) return 0;
            if (links) {
                const entity target = resolve_entity_id(world, id);
                if (!target) return 0;
                zox_link_internal(world, member, definition, target);
            }
            continue;
        }
        if (zox_has(definition, SavedLink)) return 0;
        if (*operation == save_tree_tag) {
            if (zox_component_size(world, definition)) return 0;
            if (!links) zox_add_id(member, definition);
            continue;
        }
        if (*operation != save_tree_value) return 0;
        const byte* size = save_tree_take(cursor, 1);
        if (!size || !*size || *size != saved_component_size(world, definition)) return 0;
        const byte* value = save_tree_take(cursor, *size);
        if (!value || (!links && !load_component(world, member, definition, value, *size))) return 0;
    }
}

static byte save_tree_replay(ecs* world, save_tree_cursor cursor, entity* root, byte links) {
    while (cursor.remaining) {
        ulong id, parent_id;
        entity base;
        if (!save_tree_take_id(&cursor, &id) || !id || !save_tree_take_id(&cursor, &parent_id) ||
            !save_tree_take_path(world, &cursor, &base) || (base && !zox_is_prefab(base))) return 0;
        entity member = resolve_entity_id(world, id);
        if (!links) {
            if (member || (!!parent_id != !!*root)) return 0;
            const entity parent = resolve_entity_id(world, parent_id);
            if (*root && (!parent || save_tree_owner(world, parent) != *root)) return 0;
            member = base ? zox_ins(world, base) : zox_new();
            if (!restore_entity_id(world, member, id) || (parent && !zox_set_parent(world, member, parent))) {
                zox_delete(member);
                return 0;
            }
            if (!parent) {
                *root = member;
                zox_add(member, Saver);
            }
        }
        if (!member || !save_tree_read_fields(world, &cursor, member, links)) return 0;
    }
    return *root != 0;
}

// Recreates a fresh tree from one frame. Resolve link targets after all members exist.
entity save_tree_read(ecs* world, FILE* file) {
    if (!file) return 0;
    byte* data;
    size_t length;
    if (save_frame_read(file, &data, &length) != save_frame_ready) return 0;
    entity root = 0;
    const save_tree_cursor cursor = { data, length };
    if (!save_tree_replay(world, cursor, &root, 0) || !save_tree_replay(world, cursor, &root, 1)) {
        if (root) zox_delete(root);
        root = 0;
    }
    free(data);
    return root;
}
