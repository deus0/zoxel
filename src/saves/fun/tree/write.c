static entity save_tree_defaults(ecs* world, entity member) {
    const entity source = zox_get_link(world, member, SavePrefabSource);
    return source ? source : zox_getp(world, member);
}

static byte save_tree_unmarked_slot(ecs* world, entity member, entity base, entity parent_defaults) {
    const entity base_owner = base ? zox_get_parent(world, base) : 0;
    const char* name = zox_get_name(member);
    for (entity prefab = parent_defaults; prefab; prefab = zox_getp(world, prefab)) {
        if (base_owner == prefab) return 1;
        if (name) {
            const entity child = ecs_lookup_child(world, prefab, name);
            if (child && zox_getp(world, child) == base) return 1;
        }
    }
    return 0;
}

static byte save_tree_source_operation(ecs* world, entity member, entity source) {
    const entity owner = zox_get_parent(world, source);
    const entity parent = zox_get_parent(world, member);
    for (entity base = save_tree_defaults(world, parent); base; base = zox_getp(world, base)) {
        if (base == owner) return save_tree_prefab_source;
    }
    return save_tree_detached_prefab_source;
}

static byte save_tree_find_slot(ecs* world, entity parent, entity source, entity* match) {
    *match = 0;
    iter children = zox_children(world, parent);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            if (zox_get_link(world, child, SavePrefabSource) != source) continue;
            if (*match) {
                zox_children_end(children);
                return 0;
            }
            *match = child;
        }
    }
    return 1;
}

static byte save_tree_write_omitted_slots(
    ecs* world, save_tree_buffer* buffer, entity member, entity defaults)
{
    for (entity prefab = defaults; prefab; prefab = zox_getp(world, prefab)) {
        iter children = zox_children(world, prefab);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                const entity source = zox_get_link(world, children.entities[i], SavePrefabSource);
                if (!source) continue;
                entity live;
                if (!save_tree_find_slot(world, member, source, &live) ||
                    (!live && (!save_tree_put_byte(buffer, save_tree_omit_prefab_child) ||
                        !save_tree_put_path(world, buffer, source)))) {
                    zox_children_end(children);
                    return 0;
                }
            }
        }
    }
    return 1;
}

// Flecs can enumerate a copied pair again through IsA.
static entity save_tree_next_link(ecs* world, entity member, entity definition, int* index) {
    const entity base = zox_getp(world, member);
    for (entity target; (target = zox_get_link_index_internal(world, member, definition, (*index)++)); ) {
        if (!zox_is_linked_internal(world, member, definition, target) || zox_has(target, SaveApart)) continue;
        if (base && zox_is_linked_internal(world, base, definition, target)) {
            int earlier = 0;
            while (earlier < *index - 1 &&
                zox_get_link_index_internal(world, member, definition, earlier) != target) earlier++;
            if (earlier != *index - 1) continue;
        }
        return target;
    }
    return 0;
}

// a target without an ID can't be named: the save fails, tried again once it has one; at its last (closing) it's left out,
//  logged, not the whole tree lost for it
static byte save_tree_write_links(
    ecs* world, save_tree_buffer* buffer, entity member, entity definition, entity base, byte closing)
{
    int index = 0;
    for (entity target; (target = save_tree_next_link(world, member, definition, &index)); ) {
        if (base && zox_is_linked_internal(world, base, definition, target)) continue;
        const ID* identity = zox_get(target, ID);
        if (closing && (!identity || !identity->value)) {
            zox_loge("[saves] [%s]'s [%s] to [%s] is left out, it has no ID", zox_getn(member), zox_getn(definition), zox_getn(target));
            continue;
        }
        if (!identity || !identity->value ||
            !save_tree_put_byte(buffer, save_tree_link) ||
            !save_tree_put_path(world, buffer, definition) ||
            !save_tree_put_id(buffer, identity->value)) return 0;
    }
    return 1;
}

static byte save_tree_lost_prefab_links(ecs* world, entity member, entity definition, entity base) {
    if (!base) return 0;
    int index = 0;
    for (entity target; (target = save_tree_next_link(world, base, definition, &index)); ) {
        if (!zox_is_linked_internal(world, member, definition, target)) return 1;
    }
    return 0;
}

static byte save_tree_write_definition(
    ecs* world, save_tree_buffer* buffer, entity member, entity definition, entity base, byte patch, byte closing)
{
    if (!zox_copies_from_prefab(world, definition)) base = 0;
    if (zox_has(definition, SavedLink)) {
        if (patch || save_tree_lost_prefab_links(world, member, definition, base)) {
            if (!save_tree_put_byte(buffer, save_tree_clear_links) ||
                !save_tree_put_path(world, buffer, definition)) return 0;
            base = 0;
        }
        return save_tree_write_links(world, buffer, member, definition, base, closing);
    }
    if (!zox_has_id(member, definition)) {
        return (!patch && (!base || !zox_has_id(base, definition))) ||
            (save_tree_put_byte(buffer, save_tree_remove) &&
            save_tree_put_path(world, buffer, definition));
    }
    const size_t size = zox_component_size(world, definition);
    if (!size) {
        return (!patch && base && zox_has_id(base, definition)) ||
            (save_tree_put_byte(buffer, save_tree_tag) && save_tree_put_path(world, buffer, definition));
    }
    const save_component_format format = save_component_schema(world, definition);
    const void* value = zox_get_id(member, definition);
    if (!format.size || !value) return 0;
    const void* inherited = base ? zox_get_id(base, definition) : NULL;
    if (inherited && !memcmp(value, inherited, size)) {
        return !patch || (save_tree_put_byte(buffer, save_tree_reset) &&
            save_tree_put_path(world, buffer, definition));
    }
    if (size > save_frame_max_size) return 0;
    byte header[5] = { format.code };
    for (int i = 0; i < 4; i++) header[i + 1] = (byte) (size >> (8 * i));
    if (!save_tree_put_byte(buffer, save_tree_typed_value) || !save_tree_put_path(world, buffer, definition) ||
        !save_tree_put(buffer, header, sizeof(header)) || !save_tree_put(buffer, value, size)) return 0;
    save_tree_little_endian(buffer->data + buffer->length - size, size, format.lane);
    return 1;
}

static byte save_tree_encode_node(
    ecs* world, save_tree_buffer* buffer, entity root, entity member, ulong id, ulong parent, byte all_detail)
{
    const entity base = zox_getp(world, member);
    const entity source = parent ? zox_get_link(world, member, SavePrefabSource) : 0;
    if ((base && (!zox_is_prefab(base) || zox_has_multiple_prefab_bases(world, member))) ||
        !save_tree_put_id(buffer, id) || !save_tree_put_id(buffer, parent) ||
        !save_tree_put_path(world, buffer, base == source ? 0 : base)) return 0;
    if (source && (!save_tree_put_byte(buffer, save_tree_source_operation(world, member, source)) ||
        !save_tree_put_path(world, buffer, source))) return 0;
    if (parent && !source) {
        const entity parent_defaults = save_tree_defaults(world, zox_get_parent(world, member));
        if (parent_defaults && (save_tree_unmarked_slot(world, member, base, parent_defaults) ||
            !save_tree_put_byte(buffer, save_tree_dynamic_member))) return 0;
    }
    const entity defaults = source ? source : base;
    if (defaults && !save_tree_write_omitted_slots(world, buffer, member, defaults)) return 0;

    iter definitions = zox_each(world, Saved);
    while (zox_each_next(definitions)) {
        for (int i = 0; i < definitions.count; i++) {
            const entity definition = definitions.entities[i];
            if (definition == zox_id(ID) || (!all_detail && !save_definition_at_lod(world, root, definition))) continue;
            if (!save_tree_write_definition(world, buffer, member, definition, defaults, 0, all_detail)) {
                zox_children_end(definitions);
                return 0;
            }
        }
    }
    return save_tree_put_byte(buffer, save_tree_end);
}

static byte save_tree_encode(
    ecs* world, save_tree_buffer* buffer, entity root, entity member, ulong parent, uint depth, byte all_detail)
{
    const ID* identity = zox_get(member, ID);
    if (!identity || !identity->value || zox_is_prefab(member) ||
        (member != root && zox_has(member, Saver))) return 1;
    if (depth >= 256 ||
        !save_tree_encode_node(world, buffer, root, member, identity->value, parent, all_detail)) return 0;
    iter children = zox_children(world, member);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (!save_tree_encode(world, buffer, root, children.entities[i], identity->value, depth + 1, all_detail)) {
                zox_children_end(children);
                return 0;
            }
        }
    }
    return 1;
}

// Writes one complete initial tree transaction to an exclusively owned stream.
static byte save_tree_write_detail(ecs* world, entity root, FILE* file, byte all_detail) {
    if (!file || !root || save_tree_owner(world, root) != root) return 0;
    save_tree_buffer buffer = { 0 };
    const byte written = save_tree_encode(world, &buffer, root, root, 0, 0, all_detail) &&
        save_frame_write(file, buffer.data, buffer.length);
    free(buffer.data);
    return written;
}

byte save_tree_write(ecs* world, entity root, FILE* file) {
    return save_tree_write_detail(world, root, file, 0);
}
