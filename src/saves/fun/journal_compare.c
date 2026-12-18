// Compare pending fields against the committed stream, without a second
// in-memory copy of the saved state. The pending queue is ordered by ID.
typedef struct {
    size_t field;
    byte* seen;
    size_t count;
    size_t matches;
    byte known;
    byte extra;
} save_journal_link_match;

typedef struct {
    save_pending_field* fields;
    size_t count;
    save_journal_link_match* links;
    size_t link_count;
} save_journal_comparison;

static int save_journal_match_order(const void* left, const void* right) {
    const save_journal_link_match* a = left;
    const save_journal_link_match* b = right;
    return (a->field > b->field) - (a->field < b->field);
}

static save_journal_link_match* save_journal_find_match(save_journal_comparison comparison, size_t field) {
    const save_journal_link_match key = { .field = field };
    return comparison.link_count ?
        bsearch(&key, comparison.links, comparison.link_count, sizeof(*comparison.links), save_journal_match_order) :
        NULL;
}

static void save_journal_clear_match(save_journal_link_match* match) {
    if (match->count) memset(match->seen, 0, match->count);
    match->matches = 0;
    match->extra = 0;
    match->known = 1;
}

static void save_journal_match_target(
    ecs* world, const save_pending_field* pending, save_journal_link_match* match, entity inherited, ulong id)
{
    if (zox_has_id(pending->definition, EcsExclusive)) save_journal_clear_match(match);
    int index = 0;
    for (size_t i = 0; i < match->count; i++) {
        const entity target = save_tree_next_link(world, pending->member, pending->definition, &index);
        if (inherited ? target == inherited : target && zox_has(target, ID) && zox_getv(target, ID) == id) {
            if (!match->seen[i]) {
                match->seen[i] = 1;
                match->matches++;
            }
            return;
        }
    }
    match->extra = 1;
}

static size_t save_journal_first_field(save_journal_comparison comparison, ulong id) {
    size_t low = 0, high = comparison.count;
    while (low < high) {
        const size_t middle = low + (high - low) / 2;
        if (comparison.fields[middle].id < id) low = middle + 1;
        else high = middle;
    }
    return low;
}

static byte save_journal_matches_prefab(ecs* world, const save_pending_field* pending, entity base) {
    const entity definition = pending->definition;
    const entity inherited = base && zox_copies_from_prefab(world, definition) ? base : 0;
    const size_t size = zox_component_size(world, definition);
    if (!size) {
        return zox_has_id(pending->member, definition) ==
            (inherited && zox_has_id(inherited, definition));
    }
    const void* live = zox_get_id(pending->member, definition);
    const void* saved = inherited ? zox_get_id(inherited, definition) : NULL;
    return live && saved ? !memcmp(live, saved, size) : live == saved;
}

static byte save_journal_matches_value(ecs* world, entity member, const save_tree_field_record* field) {
    const byte* current = zox_get_id(member, field->definition);
    if (!current || !save_tree_value_compatible(world, field)) return 0;
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    if (field->operation == save_tree_typed_value) {
        const byte lane = save_component_schema(world, field->definition).lane;
        for (size_t i = 0; i < field->size; i += lane) {
            for (size_t j = 0; j < lane; j++) {
                if (current[i + j] != field->value[i + lane - 1 - j]) return 0;
            }
        }
        return 1;
    }
#endif
    return !memcmp(current, field->value, field->size);
}

static byte save_journal_compare_member(
    ecs* world, save_tree_cursor* cursor, save_journal_comparison comparison, ulong id, byte node)
{
    const size_t first = save_journal_first_field(comparison, id);
    size_t end = first;
    while (end < comparison.count && comparison.fields[end].id == id) end++;
    if (node) {
        if (!save_tree_take(cursor, 8)) return 0; // Parent ID.
        if (first == end) {
            if (!save_tree_skip_path(cursor)) return 0;
            save_tree_take_dynamic(cursor);
            if (save_tree_has_source(cursor)) {
                save_tree_take(cursor, 1);
                if (!save_tree_skip_path(cursor)) return 0;
            }
        } else {
            entity base;
            if (!save_tree_take_node_base(world, cursor, &base)) return 0;
            save_tree_take_dynamic(cursor);
            if (save_tree_has_source(cursor)) {
                save_tree_take(cursor, 1);
                entity source;
                if (!save_tree_take_path_lookup(world, cursor, &source, 0)) return 0;
                if (source) base = source;
            }
            for (size_t i = first; i < end; i++) {
                save_pending_field* pending = &comparison.fields[i];
                save_journal_link_match* match = save_journal_find_match(comparison, i);
                if (match) {
                    save_journal_clear_match(match);
                    if (base && zox_copies_from_prefab(world, pending->definition)) {
                        int index = 0;
                        for (entity target; (target = save_tree_next_link(world, base, pending->definition, &index)); ) {
                            save_journal_match_target(world, pending, match, target, 0);
                        }
                    }
                    continue;
                }
                pending->unchanged = zox_alive(pending->member) &&
                    zox_alive(pending->definition) && !zox_has(pending->definition, SavedLink) &&
                    save_journal_matches_prefab(world, pending, base);
            }
        }
    }
    for (;;) {
        save_tree_field_record field;
        if (!save_tree_take_field(world, cursor, &field, first != end)) return 0;
        if (field.operation == save_tree_end) return 1;
        for (size_t i = first; i < end; i++) {
            save_pending_field* pending = &comparison.fields[i];
            if (pending->definition != field.definition || !zox_alive(pending->member)) continue;
            if (field.operation == save_tree_link || field.operation == save_tree_clear_links) {
                save_journal_link_match* match = save_journal_find_match(comparison, i);
                if (match) {
                    if (field.operation == save_tree_clear_links) save_journal_clear_match(match);
                    else save_journal_match_target(world, pending, match, 0, field.target);
                }
                continue;
            }
            if (field.operation == save_tree_value || field.operation == save_tree_typed_value) {
                pending->unchanged = save_journal_matches_value(world, pending->member, &field);
            } else if (field.operation == save_tree_reset) {
                pending->unchanged = saved_component_size(world, field.definition) &&
                    save_journal_matches_prefab(world, pending, save_tree_defaults(world, pending->member));
            } else if (field.operation == save_tree_remove) {
                pending->unchanged = !zox_has_id(pending->member, field.definition);
            } else if (field.operation == save_tree_tag) {
                pending->unchanged = zox_has_id(pending->member, field.definition);
            }
        }
    }
}

static byte save_journal_compare_members(
    ecs* world, save_tree_cursor cursor, save_journal_comparison comparison, byte kind)
{
    while (cursor.remaining) {
        byte node = kind == save_tree_patch_branch;
        byte operation = 0;
        if (kind == save_tree_patch_structure) {
            operation = *save_tree_take(&cursor, 1);
            if (operation < save_tree_structure_add || operation > save_tree_structure_remove) return 0;
            node = operation == save_tree_structure_add;
        }
        ulong id;
        if (!save_tree_take_id(&cursor, &id) || !id) return 0;
        if (operation == save_tree_structure_remove) {
            for (size_t i = save_journal_first_field(comparison, id);
                i < comparison.count && comparison.fields[i].id == id; i++) {
                comparison.fields[i].unchanged = 0;
            }
        } else if (operation == save_tree_structure_move) {
            if (!save_tree_take(&cursor, 8)) return 0;
        } else if (!save_journal_compare_member(world, &cursor, comparison, id, node)) {
            return 0;
        }
        if (kind == save_tree_patch_fields) return !cursor.remaining;
    }
    return 1;
}

static byte save_journal_compare_patch(ecs* world, save_tree_cursor cursor, save_journal_comparison comparison) {
    ulong marker;
    if (!save_tree_take_id(&cursor, &marker) || marker) return 0;
    const byte* kind = save_tree_take(&cursor, 1);
    if (!kind) return 0;
    if (*kind == save_tree_patch_transaction) {
        ulong size;
        if (!save_tree_take_id(&cursor, &size) || size <= 8 || size >= cursor.remaining) return 0;
        const byte* structure = save_tree_take(&cursor, (size_t) size);
        const save_tree_cursor first = { structure, (size_t) size };
        return cursor.remaining > 8 && structure[8] == save_tree_patch_structure &&
            cursor.next[8] == save_tree_patch_batch_fields &&
            save_journal_compare_patch(world, first, comparison) &&
            save_journal_compare_patch(world, cursor, comparison);
    }
    if (*kind == save_tree_patch_remove) {
        ulong id;
        if (!save_tree_take_id(&cursor, &id) || cursor.remaining) return 0;
        for (size_t i = save_journal_first_field(comparison, id);
            i < comparison.count && comparison.fields[i].id == id; i++) {
            comparison.fields[i].unchanged = 0;
        }
        return 1;
    }
    return (*kind == save_tree_patch_branch || *kind == save_tree_patch_structure ||
        *kind == save_tree_patch_fields || *kind == save_tree_patch_batch_fields) &&
        save_journal_compare_members(world, cursor, comparison, *kind);
}

static byte save_journal_compare(
    ecs* world, entity root, FILE* file, save_journal_state* state, byte closing)
{
    byte compare = 0;
    size_t link_count = 0;
    for (size_t i = 0; i < state->count; i++) {
        save_pending_field* field = &state->fields[i];
        field->unchanged = 0;
        if (!zox_alive(field->member) ||
            !save_definition_eligible(world, root, field->definition, closing)) continue;
        compare = 1;
        link_count += zox_has(field->definition, SavedLink);
    }
    if (!compare) return 1;
    if (fseek(file, 0, SEEK_SET) != 0) return 0;
    save_journal_comparison comparison = { .fields = state->fields, .count = state->count };
    byte ok = 1;
    if (link_count) {
        comparison.links = calloc(link_count, sizeof(*comparison.links));
        ok = comparison.links != NULL;
        for (size_t i = 0; i < state->count && ok; i++) {
            const save_pending_field* field = &state->fields[i];
            if (!zox_alive(field->member) ||
                !save_definition_eligible(world, root, field->definition, closing) ||
                !zox_has(field->definition, SavedLink)) continue;
            save_journal_link_match* match = &comparison.links[comparison.link_count++];
            match->field = i;
            int index = 0;
            while (save_tree_next_link(world, field->member, field->definition, &index)) match->count++;
            if (match->count) {
                match->seen = calloc(match->count, 1);
                ok = match->seen != NULL;
            }
        }
    }
    long position = 0;
    while (ok && position < state->committed) {
        byte* data;
        size_t length;
        const enum save_frame_result result = save_frame_read(file, &data, &length);
        const save_tree_cursor cursor = { data, length };
        ok = result == save_frame_ready && (position ?
            save_journal_compare_patch(world, cursor, comparison) :
            save_journal_compare_members(world, cursor, comparison, save_tree_patch_branch));
        free(data);
        position = ftell(file);
        if (position < 0 || position > state->committed) ok = 0;
    }
    for (size_t i = 0; i < comparison.link_count; i++) {
        const save_journal_link_match* match = &comparison.links[i];
        comparison.fields[match->field].unchanged =
            match->known && !match->extra && match->matches == match->count;
        free(match->seen);
    }
    free(comparison.links);
    return ok && position == state->committed && fseek(file, state->committed, SEEK_SET) == 0;
}
