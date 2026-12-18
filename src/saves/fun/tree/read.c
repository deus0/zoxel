static byte save_tree_reset_field(ecs* world, entity member, entity definition) {
    const entity base = save_tree_defaults(world, member);
    if (!zox_copies_from_prefab(world, definition)) return 0;
    const void* value = base ? zox_get_id(base, definition) : NULL;
    if (value) return load_component(world, member, definition, value, saved_component_size(world, definition));
    zox_remove_id(member, definition);
    return 1;
}

static byte save_tree_read_value(ecs* world, entity member, const save_tree_field_record* field) {
    if (!save_tree_value_compatible(world, field)) return 1;
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    if (field->operation == save_tree_typed_value) {
        byte* native = malloc(field->size);
        if (!native) return 0;
        memcpy(native, field->value, field->size);
        save_tree_little_endian(native, field->size, save_component_schema(world, field->definition).lane);
        const byte ok = load_component(world, member, field->definition, native, field->size);
        free(native);
        return ok;
    }
#endif
    return load_component(world, member, field->definition, field->value, field->size);
}

static byte save_tree_read_fields(
    ecs* world, save_tree_cursor* cursor, entity member, save_replay_links* links)
{
    for (;;) {
        save_tree_field_record field;
        if (!save_tree_take_field(world, cursor, &field, 1)) return 0;
        if (field.operation == save_tree_end) return 1;
        const entity definition = field.definition;
        if (!definition) continue;
        if (field.operation == save_tree_omit_prefab_child) {
            entity child;
            if (!save_tree_find_slot(world, member, definition, &child) ||
                (child && zox_has(child, ID))) return 0;
            if (child) zox_delete(child);
            continue;
        }
        if (zox_has(definition, SavedLink)) {
            if (field.operation != save_tree_clear_links && field.operation != save_tree_link) continue;
            if (!save_replay_link_add(links, member, definition,
                field.operation == save_tree_link ? field.target : 0)) return 0;
            continue;
        }
        if (field.operation == save_tree_remove) {
            zox_remove_id(member, definition);
            continue;
        }
        if (field.operation == save_tree_reset) {
            if (!saved_component_size(world, definition)) continue;
            if (!save_tree_reset_field(world, member, definition)) return 0;
            continue;
        }
        if (field.operation == save_tree_tag) {
            if (!zox_component_size(world, definition)) zox_add_id(member, definition);
            continue;
        }
        if ((field.operation == save_tree_value || field.operation == save_tree_typed_value) &&
            !save_tree_read_value(world, member, &field)) return 0;
    }
}

static entity save_tree_spawn_member(ecs* world, ulong id, entity base, entity parent) {
    const entity member = zox_new();
    // Validate identity once, before applying prefab defaults or parenting.
    if (!restore_entity_id(world, member, id) || (parent && !zox_set_parent(world, member, parent))) {
        zox_delete(member);
        return 0;
    }
    if (!parent) {
        zox_add(member, Saver);
        zox_add(member, Loading);
    }
    if (base) zox_apply_prefab(member, base);
    return member;
}

static entity save_tree_restore_member(
    ecs* world, save_tree_cursor* cursor, ulong id, entity base, entity parent)
{
    if (!save_tree_has_source(cursor)) {
        const byte dynamic = save_tree_take_dynamic(cursor);
        if (!parent && dynamic) return 0;
        if (parent && !dynamic && save_tree_defaults(world, parent)) {
            iter children = zox_children(world, parent);
            while (zox_children_next(children)) {
                for (int i = 0; i < children.count; i++) {
                    const entity child = children.entities[i];
                    if (!zox_has(child, ID) && zox_getp(world, child) == base) {
                        zox_children_end(children);
                        return 0;
                    }
                }
            }
        }
        return save_tree_spawn_member(world, id, base, parent);
    }
    const byte operation = *save_tree_take(cursor, 1);
    entity source;
    if (!parent || !save_tree_take_path_lookup(world, cursor, &source, 0)) return 0;
    if (!source) return save_tree_spawn_member(world, id, base, parent);
    if (operation == save_tree_detached_prefab_source) {
        return zox_is_prefab(source) ? save_tree_spawn_member(world, id, source, parent) : 0;
    }
    entity matched;
    return save_tree_find_slot(world, parent, source, &matched) && matched && !zox_has(matched, ID) &&
        restore_entity_id(world, matched, id) ? matched : 0;
}

static byte save_tree_replay(
    ecs* world, save_tree_cursor cursor, entity* root, save_replay_links* links)
{
    while (cursor.remaining) {
        ulong id, parent_id;
        entity base;
        if (!save_tree_take_id(&cursor, &id) || !id || !save_tree_take_id(&cursor, &parent_id) ||
            !save_tree_take_node_base(world, &cursor, &base) || (base && !zox_is_prefab(base))) return 0;
        if (!!parent_id != !!*root) return 0;
        const entity parent = *root && parent_id == zox_getv(*root, ID) ?
            *root : resolve_entity_id(world, parent_id);
        if (*root && (!parent || save_tree_owner(world, parent) != *root)) return 0;
        const entity member = save_tree_restore_member(world, &cursor, id, base, parent);
        if (!member) return 0;
        if (!parent) {
            *root = member;
        }
        if (!save_tree_read_fields(world, &cursor, member, links)) return 0;
    }
    return *root != 0;
}

static byte save_tree_replay_structure(
    ecs* world, save_tree_cursor cursor, entity root, save_replay_links* links)
{
    while (cursor.remaining) {
        const byte* operation = save_tree_take(&cursor, 1);
        ulong id;
        if (!operation || !save_tree_take_id(&cursor, &id) || !id) return 0;
        const entity member = *operation == save_tree_structure_add ? 0 : resolve_entity_id(world, id);
        if (member && (member == root || save_tree_owner(world, member) != root)) return 0;
        if (*operation == save_tree_structure_remove) {
            if (member) {
                if (!save_replay_link_remove_branch(world, links, member, 0)) return 0;
                zox_delete(member);
            }
            continue;
        }
        ulong parent_id;
        if (!save_tree_take_id(&cursor, &parent_id) || !parent_id) return 0;
        const entity parent = resolve_entity_id(world, parent_id);
        if (!parent || save_tree_owner(world, parent) != root) return 0;
        if (*operation == save_tree_structure_move) {
            if (!member) return 0;
            for (entity ancestor = parent; ancestor; ancestor = zox_get_parent(world, ancestor)) {
                if (ancestor == member) return 0;
            }
            if (!zox_set_parent(world, member, parent)) return 0;
            continue;
        }
        entity base;
        if (*operation != save_tree_structure_add || !save_tree_take_node_base(world, &cursor, &base) ||
            (base && !zox_is_prefab(base))) return 0;
        const entity added = save_tree_restore_member(world, &cursor, id, base, parent);
        if (!added || !save_tree_read_fields(world, &cursor, added, links)) return 0;
    }
    return 1;
}

static byte save_tree_apply_patch(
    ecs* world, save_tree_cursor cursor, entity* root, save_replay_links* links)
{
    ulong marker;
    if (!save_tree_take_id(&cursor, &marker) || marker) return 0;
    const byte* operation = save_tree_take(&cursor, 1);
    if (!operation) return 0;
    if (*operation == save_tree_patch_branch) {
        return cursor.remaining && save_tree_replay(world, cursor, root, links);
    }
    if (*operation == save_tree_patch_structure) {
        return cursor.remaining && save_tree_replay_structure(world, cursor, *root, links);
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
        return save_tree_apply_patch(world, structural, root, links) &&
            save_tree_apply_patch(world, cursor, root, links);
    }
    if (*operation == save_tree_patch_batch_fields) {
        while (cursor.remaining) {
            ulong id;
            if (!save_tree_take_id(&cursor, &id) || !id) return 0;
            const entity member = resolve_entity_id(world, id);
            if (!member || save_tree_owner(world, member) != *root ||
                !save_tree_read_fields(world, &cursor, member, links)) return 0;
        }
        return 1;
    }
    ulong id;
    if (!save_tree_take_id(&cursor, &id) || !id) return 0;
    const entity member = resolve_entity_id(world, id);
    if (member && save_tree_owner(world, member) != *root) return 0;
    if (*operation == save_tree_patch_remove) {
        if (cursor.remaining || member == *root) return 0;
        if (member) {
            if (!save_replay_link_remove_branch(world, links, member, 0)) return 0;
            zox_delete(member);
        }
        return 1;
    }
    if (*operation != save_tree_patch_fields || !member) return 0;
    return save_tree_read_fields(world, &cursor, member, links) && !cursor.remaining;
}

static entity save_tree_read_prefix(
    ecs* world, FILE* file, long* committed, long* snapshot, save_replay_links* links)
{
    if (!file || !zox_world_writable(world)) return 0;
    byte* data;
    size_t length;
    if (save_frame_read(file, &data, &length) != save_frame_ready) return 0;
    if (snapshot) *snapshot = ftell(file);
    entity root = 0;
    const save_tree_cursor cursor = { data, length };
    if (!save_tree_replay(world, cursor, &root, links)) {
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
        const byte applied = result == save_frame_ready && save_tree_apply_patch(world, patch, &root, links);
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
    save_replay_links links = { 0 };
    entity root = save_tree_read_prefix(world, file, &committed, NULL, &links);
    if (root && !save_replay_links_resolve(world, &links)) {
        zox_delete(root);
        root = 0;
    }
    free(links.records);
    if (root) save_tree_publish_loaded(world, root);
    return root;
}
