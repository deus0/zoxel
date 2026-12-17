static byte save_journal_track_branch(
    ecs* world, entity root, entity member, byte leaving, ulong origin, uint depth)
{
    const ID* id = zox_get(member, ID);
    if (!id || !id->value || zox_is_prefab(member) || zox_has(member, Saver)) return 1;
    const SaveJournal* journal = zox_get(root, SaveJournal);
    if (!journal || !journal->value || !journal->value->committed) return 1;
    save_journal_state* state = journal->value;
    if (depth >= 256) return 0;
    if (state->branch_count == state->branch_capacity) {
        const size_t next = state->branch_capacity ? state->branch_capacity * 2 : 16;
        save_pending_branch* branches = next > state->branch_capacity && next <= SIZE_MAX / sizeof(*branches) ?
            realloc(state->branches, next * sizeof(*branches)) : NULL;
        if (!branches) return 0;
        state->branches = branches;
        state->branch_capacity = next;
    }
    const size_t sequence = state->branch_count;
    state->branches[state->branch_count++] = (save_pending_branch) {
        .member = member, .id = id->value, .sequence = sequence, .origin = origin, .leaving = leaving
    };
    // Removing the branch removes its descendants in replay. Entering a branch
    // can bring descendants whose identities were assigned outside the Saver.
    if (leaving) return 1;
    iter children = zox_children(world, member);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (!save_journal_track_branch(world, root, children.entities[i],
                0, origin ? origin : id->value, depth + 1)) {
                zox_children_end(children);
                return 0;
            }
        }
    }
    return 1;
}

static void save_journal_note_branch(ecs* world, entity member, entity parent, byte leaving) {
    const entity root = save_tree_owner(world, parent);
    if (!root) return;
    const SaveJournal* journal = zox_get(root, SaveJournal);
    if (!journal || !journal->value) return;
    save_journal_state* state = journal->value;
    const size_t before = state->branch_count;
    if (!save_journal_track_branch(world, root, member, leaving, 0, 0)) {
        if (!state->overflow) zox_loge("Could not queue changes for Saver [%llu]", (unsigned long long) root);
        state->overflow = 1;
    }
    if (state->overflow || state->branch_count != before) zox_add(root, SaveDirty);
}

static void save_journal_structure_changed(iter* it) {
    zox_sys_world();
    const byte leaving = it->event == EcsOnRemove;
    const entity pair_parent = zox_has_id_flag(it->event_id, PAIR) ? zox_pair_second(world, it->event_id) : 0;
    for (int i = 0; i < it->count; i++) {
        const entity member = it->entities[i];
        save_journal_note_branch(world, member, pair_parent ? pair_parent : zox_get_parent(world, member), leaving);
    }
}

static void save_journal_parent_replaced(iter* it) {
    zox_sys_world();
    const ParentChanged* change = it->param;
    if (!change) return;
    for (int i = 0; i < it->count; i++) {
        save_journal_note_branch(world, it->entities[i], change->value.x, 1);
        save_journal_note_branch(world, it->entities[i], change->value.y, 0);
    }
}

static int save_journal_branch_order(const void* left, const void* right) {
    const save_pending_branch* a = left;
    const save_pending_branch* b = right;
    if (a->id != b->id) return a->id < b->id ? -1 : 1;
    return (a->sequence > b->sequence) - (a->sequence < b->sequence);
}

static int save_journal_branch_depth(const void* left, const void* right) {
    const save_pending_branch* a = left;
    const save_pending_branch* b = right;
    return (a->depth > b->depth) - (a->depth < b->depth);
}

// Descendants already in the journal follow a moved ancestor without a new record.
static byte save_journal_redundant_branch(
    const save_pending_branch* pending, size_t count, const save_pending_branch* event)
{
    if (!event->origin) return 0;
    size_t low = 0, high = count;
    while (low < high) {
        const size_t mid = low + (high - low) / 2;
        if (pending[mid].id < event->origin) low = mid + 1;
        else high = mid;
    }
    return low < count && pending[low].id == event->origin && pending[low].leaving;
}

static byte save_journal_encode_structure(
    ecs* world, entity root, save_tree_buffer* buffer, save_journal_state* state, byte closing)
{
    save_pending_branch* pending = state->branches;
    const size_t count = state->branch_count;
    const save_journal_comparison comparison = { .fields = state->fields, .count = state->count };
    if (!count) return 1;
    qsort(pending, count, sizeof(*pending), save_journal_branch_order);
    save_pending_branch* changes = malloc(count * sizeof(*changes));
    if (!changes) return 0;
    size_t used = 0;
    for (size_t i = 0; i < count;) {
        if (save_journal_redundant_branch(pending, count, &pending[i])) {
            i++;
            continue;
        }
        const save_pending_branch first = pending[i++];
        save_pending_branch last = first;
        while (i < count && pending[i].id == first.id) {
            if (!save_journal_redundant_branch(pending, count, &pending[i])) last = pending[i];
            i++;
        }
        last.leaving = first.leaving;
        if (save_tree_owner(world, last.member) != root || zox_getv(last.member, ID) != last.id) {
            if (!first.leaving) continue; // A branch that entered and left between writes.
            last.member = 0;
            last.depth = UINT_MAX;
        } else {
            for (entity parent = last.member; parent != root; parent = zox_get_parent(world, parent)) {
                last.depth++;
            }
        }
        changes[used++] = last;
    }
    qsort(changes, used, sizeof(*changes), save_journal_branch_depth);
    byte ok = !used || save_tree_patch_header(buffer, save_tree_patch_structure);
    for (size_t i = 0; i < used && ok; i++) {
        const save_pending_branch* change = &changes[i];
        if (!change->member) {
            ok = save_tree_put_byte(buffer, save_tree_structure_remove) && save_tree_put_id(buffer, change->id);
            continue;
        }
        const ulong parent = zox_getv(zox_get_parent(world, change->member), ID);
        if (change->leaving) {
            ok = save_tree_put_byte(buffer, save_tree_structure_move) &&
                save_tree_put_id(buffer, change->id) && save_tree_put_id(buffer, parent);
        } else {
            ok = save_tree_put_byte(buffer, save_tree_structure_add) &&
                save_tree_encode_node(world, buffer, root, change->member, change->id, parent, closing);
            // The new node already carries its eligible fields.
            for (size_t j = save_journal_first_field(comparison, change->id);
                j < comparison.count && comparison.fields[j].id == change->id; j++) {
                comparison.fields[j].unchanged = 1;
            }
        }
    }
    free(changes);
    return ok;
}
