enum {
    save_tree_end,
    save_tree_value,
    save_tree_link,
    save_tree_tag,
    save_tree_remove,
    save_tree_reset,
    save_tree_clear_links,
    save_tree_typed_value,
    save_tree_prefab_source,
    save_tree_omit_prefab_child,
    save_tree_detached_prefab_source,
    save_tree_dynamic_member
};

enum {
    save_tree_patch_fields = 1,
    save_tree_patch_branch,
    save_tree_patch_remove,
    save_tree_patch_batch_fields,
    save_tree_patch_structure,
    save_tree_patch_transaction
};

enum {
    save_tree_structure_add = 1,
    save_tree_structure_move,
    save_tree_structure_remove
};

typedef struct {
    byte* data;
    size_t length;
    size_t capacity;
} save_tree_buffer;

typedef struct {
    const byte* next;
    size_t remaining;
} save_tree_cursor;

static byte save_tree_has_source(const save_tree_cursor* cursor) {
    return cursor->remaining && (*cursor->next == save_tree_prefab_source ||
        *cursor->next == save_tree_detached_prefab_source);
}

static byte save_tree_take_dynamic(save_tree_cursor* cursor) {
    if (!cursor->remaining || *cursor->next != save_tree_dynamic_member) return 0;
    cursor->next++;
    cursor->remaining--;
    return 1;
}

static byte save_tree_put(save_tree_buffer* buffer, const void* data, size_t size) {
    if (size > save_frame_max_size - buffer->length) return 0;
    const size_t required = buffer->length + size;
    if (required > buffer->capacity) {
        size_t capacity = buffer->capacity ? buffer->capacity : 256;
        while (capacity < required) capacity *= 2;
        byte* expanded = realloc(buffer->data, capacity);
        if (!expanded) return 0;
        buffer->data = expanded;
        buffer->capacity = capacity;
    }
    memcpy(buffer->data + buffer->length, data, size);
    buffer->length = required;
    return 1;
}

static byte save_tree_put_byte(save_tree_buffer* buffer, byte value) {
    return save_tree_put(buffer, &value, 1);
}

static void save_tree_little_endian(byte* data, size_t size, byte lane) {
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    for (size_t i = 0; i < size; i += lane) {
        for (size_t j = 0; j < lane / 2; j++) {
            const byte other = data[i + j];
            data[i + j] = data[i + lane - 1 - j];
            data[i + lane - 1 - j] = other;
        }
    }
#else
    (void) data;
    (void) size;
    (void) lane;
#endif
}

static byte save_tree_put_id(save_tree_buffer* buffer, ulong value) {
    byte bytes[8];
    for (size_t i = 0; i < sizeof(bytes); i++) bytes[i] = (byte) (value >> (8 * i));
    return save_tree_put(buffer, bytes, sizeof(bytes));
}

static byte save_tree_put_path(ecs* world, save_tree_buffer* buffer, entity target) {
    if (!target) return save_tree_put_byte(buffer, 0);
    const char* local_name = zox_get_name(target);
    if (!local_name) return 0;
    char* name = zox_get_namespace(target);
    if (!name) return 0;
    const size_t size = strlen(name);
    const byte written = size && size <= UINT8_MAX &&
        save_tree_put_byte(buffer, (byte) size) && save_tree_put(buffer, name, size);
    zox_free(name);
    return written;
}

static const byte* save_tree_take(save_tree_cursor* cursor, size_t size) {
    if (size > cursor->remaining) return NULL;
    const byte* data = cursor->next;
    cursor->next += size;
    cursor->remaining -= size;
    return data;
}

static byte save_tree_take_id(save_tree_cursor* cursor, ulong* value) {
    const byte* bytes = save_tree_take(cursor, 8);
    if (!bytes) return 0;
    *value = 0;
    for (int i = 0; i < 8; i++) *value |= (ulong) bytes[i] << (8 * i);
    return 1;
}

// an older journal's prefab, named by what it was called (its ZoxName) before it had a key of its own (an ore's
//  coin: glintor_coin, now ore_0_coin): its parent's prefab child whose name, as a key, is the path's last part
//  - the parent's children, iterated: no table; the next snapshot writes its key (a journal migrates as it saves)
//  - a former name made unique (glintor_coin_2) isn't found
static entity save_tree_lookup_former(ecs* world, char* path) {
    char* last = strrchr(path, '.');
    if (!last || last == path) return 0;
    *last = 0;
    const entity parent = zox_lookup_namespace(world, path);
    *last = '.';
    if (!parent) return 0;
    entity found = 0;
    iter it = zox_children(world, parent);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            const entity child = it.entities[i];
            const ZoxName* former = zox_get(child, ZoxName);
            char key[64];
            if (former && zox_is_prefab(child) && zox_persistent_key(former->value, key, sizeof(key)) &&
                !strcmp(key, last + 1))
            {
                found = child;
            }
        }
    }
    if (found) zox_log("saves, [%s] is now [%s] (a key of its own)", path, zox_get_name(found));
    return found;
}

static byte save_tree_take_path_lookup(ecs* world, save_tree_cursor* cursor, entity* target, byte allow_empty) {
    const byte* size = save_tree_take(cursor, 1);
    if (!size) return 0;
    *target = 0;
    if (!*size) return allow_empty;
    const byte* bytes = save_tree_take(cursor, *size);
    if (!bytes || memchr(bytes, 0, *size)) return 0;
    char name[UINT8_MAX + 2];
    name[0] = '.';
    memcpy(name + 1, bytes, *size);
    name[1 + *size] = 0;
    *target = zox_lookup_namespace(world, name);
    if (!*target) *target = save_tree_lookup_former(world, name);
    if (!*target) zox_logw("saves, no prefab [%s] (renamed?)", name);
    return 1;
}

static byte save_tree_take_node_base(ecs* world, save_tree_cursor* cursor, entity* target) {
    if (!cursor->remaining) return 0;
    const byte named = *cursor->next;
    if (!save_tree_take_path_lookup(world, cursor, target, 1)) return 0;
    // A saved slot can outlive its prefab definition.
    return !named || *target || save_tree_has_source(cursor);
}

typedef struct {
    byte operation;
    entity definition;
    const byte* value;
    size_t size;
    ulong target;
    byte schema;
} save_tree_field_record;

static byte save_tree_value_compatible(ecs* world, const save_tree_field_record* field) {
    const save_component_format format = save_component_schema(world, field->definition);
    return field->size == format.size && (field->operation == save_tree_typed_value ?
        field->schema == format.code : format.code <= save_component_legacy_last);
}

static byte save_tree_skip_path(save_tree_cursor* cursor) {
    const byte* size = save_tree_take(cursor, 1);
    return size && save_tree_take(cursor, *size);
}

// Decode the record once for replay and for read-only journal comparison.
static byte save_tree_take_field(
    ecs* world, save_tree_cursor* cursor, save_tree_field_record* field, byte lookup)
{
    const byte* operation = save_tree_take(cursor, 1);
    if (!operation || *operation == save_tree_prefab_source || *operation > save_tree_omit_prefab_child) return 0;
    field->operation = *operation;
    if (*operation == save_tree_end) return 1;
    if (lookup) {
        if (!save_tree_take_path_lookup(world, cursor, &field->definition, 0) ||
            field->definition == zox_id(ID)) return 0;
        if (*operation != save_tree_omit_prefab_child &&
            (!field->definition || !zox_has(field->definition, Saved))) field->definition = 0;
    } else if (!save_tree_skip_path(cursor)) {
        return 0;
    }
    if (*operation == save_tree_link) return save_tree_take_id(cursor, &field->target) && field->target;
    if (*operation == save_tree_typed_value) {
        const byte* header = save_tree_take(cursor, 5);
        if (!header || !header[0]) return 0;
        field->schema = header[0];
        field->size = 0;
        for (int i = 0; i < 4; i++) field->size |= (size_t) header[i + 1] << (8 * i);
        return field->size && (field->value = save_tree_take(cursor, field->size));
    }
    if (*operation != save_tree_value) return 1;
    const byte* size = save_tree_take(cursor, 1);
    if (!size || !*size) return 0;
    field->size = *size;
    field->value = save_tree_take(cursor, *size);
    return field->value != NULL;
}
