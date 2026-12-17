static byte save_tree_reset_field(ecs* world, entity member, entity definition) {
    const entity base = zox_getp(world, member);
    if (!base || !zox_copies_from_prefab(world, definition)) return 0;
    byte value[sizeof(ulong) + sizeof(double)];
    const size_t size = save_component(world, base, definition, value, sizeof(value));
    if (size) return load_component(world, member, definition, value, size);
    zox_remove_id(member, definition);
    return 1;
}

static byte save_tree_read_fields(
    ecs* world, save_tree_cursor* cursor, entity member, byte links, byte* has_links)
{
    for (;;) {
        const byte* operation = save_tree_take(cursor, 1);
        if (!operation) return 0;
        if (*operation == save_tree_end) return 1;
        entity definition;
        if (!save_tree_take_path(world, cursor, &definition) || !definition ||
            definition == zox_id(ID) || !zox_has(definition, Saved)) return 0;
        if (*operation == save_tree_link) {
            *has_links = 1;
            ulong id;
            if (!zox_has(definition, SavedLink) || !save_tree_take_id(cursor, &id) || !id) return 0;
            if (links) {
                const entity target = resolve_entity_id(world, id);
                if (!target) return 0;
                zox_link_internal(world, member, definition, target);
            }
            continue;
        }
        if (zox_has(definition, SavedLink)) {
            if (*operation != save_tree_clear_links) return 0;
            *has_links = 1;
            if (links) zox_unlink_all_internal(world, member, definition);
            continue;
        }
        if (*operation == save_tree_remove) {
            if (!links) zox_remove_id(member, definition);
            continue;
        }
        if (*operation == save_tree_reset) {
            if (!links && !save_tree_reset_field(world, member, definition)) return 0;
            continue;
        }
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

static byte save_tree_replay(
    ecs* world, save_tree_cursor cursor, entity* root, byte links, byte* has_links)
{
    while (cursor.remaining) {
        ulong id, parent_id;
        entity base;
        if (!save_tree_take_id(&cursor, &id) || !id || !save_tree_take_id(&cursor, &parent_id) ||
            !save_tree_take_path(world, &cursor, &base) || (base && !zox_is_prefab(base))) return 0;
        entity member = resolve_entity_id(world, id);
        if (!links) {
            if (member || (!!parent_id != !!*root)) return 0;
            const entity parent = *root && parent_id == zox_getv(*root, ID) ?
                *root : resolve_entity_id(world, parent_id);
            if (*root && (!parent || save_tree_owner(world, parent) != *root)) return 0;
            member = base ? zox_ins(world, base) : zox_new();
            if (!restore_entity_id(world, member, id) || (parent && !zox_set_parent(world, member, parent))) {
                zox_delete(member);
                return 0;
            }
            if (!parent) {
                *root = member;
                zox_add(member, Saver);
                zox_add(member, Loading);
            }
        }
        if (!member || !save_tree_read_fields(world, &cursor, member, links, has_links)) return 0;
    }
    return *root != 0;
}

static byte save_tree_replay_nodes(ecs* world, save_tree_cursor cursor, entity* root) {
    byte links = 0;
    return save_tree_replay(world, cursor, root, 0, &links) &&
        (!links || save_tree_replay(world, cursor, root, 1, &links));
}

static byte save_tree_replay_structure(
    ecs* world, save_tree_cursor cursor, entity root, byte links, byte* has_links)
{
    while (cursor.remaining) {
        const byte* operation = save_tree_take(&cursor, 1);
        ulong id;
        if (!operation || !save_tree_take_id(&cursor, &id) || !id) return 0;
        entity member = resolve_entity_id(world, id);
        if (member && (member == root || save_tree_owner(world, member) != root)) return 0;
        if (*operation == save_tree_structure_remove) {
            if (!links && member) zox_delete(member);
            continue;
        }
        ulong parent_id;
        if (!save_tree_take_id(&cursor, &parent_id) || !parent_id) return 0;
        const entity parent = resolve_entity_id(world, parent_id);
        if (!parent || save_tree_owner(world, parent) != root) return 0;
        if (*operation == save_tree_structure_move) {
            if (!member) return 0;
            if (!links) {
                for (entity ancestor = parent; ancestor; ancestor = zox_get_parent(world, ancestor)) {
                    if (ancestor == member) return 0;
                }
                if (!zox_set_parent(world, member, parent)) return 0;
            }
            continue;
        }
        entity base;
        if (*operation != save_tree_structure_add || !save_tree_take_path(world, &cursor, &base) ||
            (base && !zox_is_prefab(base))) return 0;
        if (!links) {
            if (member) return 0;
            member = base ? zox_ins(world, base) : zox_new();
            if (!restore_entity_id(world, member, id) || !zox_set_parent(world, member, parent)) {
                zox_delete(member);
                return 0;
            }
        }
        if (!member || !save_tree_read_fields(world, &cursor, member, links, has_links)) return 0;
    }
    return 1;
}

static byte save_tree_apply_fields(ecs* world, save_tree_cursor* cursor, entity member) {
    save_tree_cursor fields = *cursor;
    byte links = 0;
    return save_tree_read_fields(world, cursor, member, 0, &links) &&
        (!links || save_tree_read_fields(world, &fields, member, 1, &links));
}

static byte save_tree_apply_patch(ecs* world, save_tree_cursor cursor, entity* root) {
    ulong marker;
    if (!save_tree_take_id(&cursor, &marker) || marker) return 0;
    const byte* operation = save_tree_take(&cursor, 1);
    if (!operation) return 0;
    if (*operation == save_tree_patch_branch) {
        return cursor.remaining && save_tree_replay_nodes(world, cursor, root);
    }
    if (*operation == save_tree_patch_structure) {
        byte links = 0;
        return cursor.remaining && save_tree_replay_structure(world, cursor, *root, 0, &links) &&
            (!links || save_tree_replay_structure(world, cursor, *root, 1, &links));
    }
    if (*operation == save_tree_patch_transaction) {
        ulong size;
        if (!save_tree_take_id(&cursor, &size) || !size || size >= cursor.remaining) return 0;
        const byte* structure = save_tree_take(&cursor, (size_t) size);
        const size_t size_offset = 8;
        if (size <= size_offset || cursor.remaining <= size_offset ||
            structure[size_offset] != save_tree_patch_structure ||
            cursor.next[size_offset] != save_tree_patch_batch_fields) return 0;
        const save_tree_cursor structural = { structure, (size_t) size };
        return save_tree_apply_patch(world, structural, root) && save_tree_apply_patch(world, cursor, root);
    }
    if (*operation == save_tree_patch_batch_fields) {
        while (cursor.remaining) {
            ulong id;
            if (!save_tree_take_id(&cursor, &id) || !id) return 0;
            const entity member = resolve_entity_id(world, id);
            if (!member || save_tree_owner(world, member) != *root ||
                !save_tree_apply_fields(world, &cursor, member)) return 0;
        }
        return 1;
    }
    ulong id;
    if (!save_tree_take_id(&cursor, &id) || !id) return 0;
    const entity member = resolve_entity_id(world, id);
    if (member && save_tree_owner(world, member) != *root) return 0;
    if (*operation == save_tree_patch_remove) {
        if (cursor.remaining || member == *root) return 0;
        if (member) zox_delete(member);
        return 1;
    }
    if (*operation != save_tree_patch_fields || !member) return 0;
    return save_tree_apply_fields(world, &cursor, member) && !cursor.remaining;
}

static entity save_tree_read_prefix(ecs* world, FILE* file, long* committed, long* snapshot) {
    if (!file) return 0;
    byte* data;
    size_t length;
    if (save_frame_read(file, &data, &length) != save_frame_ready) return 0;
    if (snapshot) *snapshot = ftell(file);
    entity root = 0;
    const save_tree_cursor cursor = { data, length };
    if (!save_tree_replay_nodes(world, cursor, &root)) {
        if (root) zox_delete(root);
        root = 0;
    }
    free(data);
    while (root) {
        const long position = ftell(file);
        const enum save_frame_result result = save_frame_read(file, &data, &length);
        if (position >= 0 && (result == save_frame_end || result == save_frame_incomplete)) {
            *committed = position;
            break;
        }
        const save_tree_cursor patch = { data, length };
        const byte applied = result == save_frame_ready && save_tree_apply_patch(world, patch, &root);
        free(data);
        if (!applied) {
            zox_delete(root);
            root = 0;
        }
    }
    return root;
}

static void save_tree_publish_loaded(ecs* world, entity root) {
    zox_remove(root, Loading);
    zox_add(root, Loaded);
}

// Recreates a fresh tree from the journal and ignores an interrupted final frame.
entity save_tree_read(ecs* world, FILE* file) {
    long committed;
    const entity root = save_tree_read_prefix(world, file, &committed, NULL);
    if (root) save_tree_publish_loaded(world, root);
    return root;
}
