zox_tag(SaveTestPrefabLink);
zox_tag(SaveTestPrefabInit);

enum { save_test_slot_depth = 8 };

static entity zox_tst_save_slot(ecs* world, entity parent, const char* name) {
    const entity slot = zox_new();
    zox_make_prefab(slot);
    zox_set_parent_non_fragment(world, slot, parent);
    zox_set_name(slot, name);
    zox_link(world, slot, SavePrefabSource, slot);
    return slot;
}

static entity zox_tst_save_reconcile_prefab(ecs* world, byte evolved, entity* socket) {
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "reconcile_fixture");
    if (evolved) {
        const entity introduced = zox_tst_save_slot(world, prefab, "introduced_socket");
        zox_setv(introduced, SaveTestDouble, 7.5);
    }
    const entity child = *socket = zox_tst_save_slot(world, prefab, "socket");
    zox_setv(child, SaveTestInt, 12);
    zox_setv(child, SaveTestUint, evolved ? 50 : 31);
    const entity nested = zox_tst_save_slot(world, child, "nested_socket");
    zox_setv(nested, SaveTestFloat, 3.5f);
    entity deeper = nested;
    for (int depth = 2; depth < save_test_slot_depth; depth++) {
        deeper = zox_tst_save_slot(world, deeper, "nested_socket");
        zox_setv(deeper, SaveTestFloat, (float) depth);
    }
    const entity retired = zox_tst_save_slot(world, prefab, "retired_socket");
    zox_add(retired, SaveTestTag);
    return prefab;
}

static void zox_tst_save_prefab_reconcile_check(ecs* world) {
    const char* path = zox_tst_path("reconciled-prefab.zox");
    const entity anchor = zox_new();
    assign_entity_id(world, anchor);
    entity child;
    entity prefab = zox_tst_save_reconcile_prefab(world, 0, &child);
    entity source = zox_ins(world, prefab);
    const entity socket = zox_get_child_by_id(world, source, zox_id(SaveTestInt));
    const entity retired_socket = zox_get_child_by_id(world, source, zox_id(SaveTestTag));
    const entity nested_socket = socket ? zox_get_child_by_id(world, socket, zox_id(SaveTestFloat)) : 0;
    zox_tst_check(socket && retired_socket && nested_socket && zox_get_children_count(world, source) == 2,
        "fixture did not instantiate both prefab sockets");
    zox_tst_check(socket && zox_get_link(world, socket, SavePrefabSource) == child,
        "non-fragmenting prefab instantiation did not preserve source provenance");
    if (socket && retired_socket && nested_socket) {
        zox_add(source, Saver);
        const ulong root_id = assign_entity_id(world, source);
        const ulong socket_id = assign_entity_id(world, socket);
        const ulong nested_id = assign_entity_id(world, nested_socket);
        ulong deeper_ids[save_test_slot_depth - 2] = { 0 };
        entity deeper = nested_socket;
        for (size_t i = 0; i < sizeof(deeper_ids) / sizeof(*deeper_ids) && deeper; i++) {
            deeper = zox_get_child_by_id(world, deeper, zox_id(SaveTestFloat));
            if (deeper) deeper_ids[i] = assign_entity_id(world, deeper);
        }
        assign_entity_id(world, retired_socket);
        zox_delete(retired_socket);
        const entity dynamic = zox_new();
        zox_set_parent_non_fragment(world, dynamic, source);
        const ulong dynamic_id = assign_entity_id(world, dynamic);
        zox_setv(dynamic, SaveTestInt, 19);
        zox_link(world, dynamic, SaveTestPrefabLink, nested_socket);
        zox_setv(socket, SaveTestInt, 27);
        int cycle = 0;
        for (; cycle < 100 && source; cycle++) {
            FILE* file = fopen(path, "wb");
            const byte written = file && save_tree_write(world, source, file);
            if (file) fclose(file);
            zox_delete(source);
            source = 0;
            if (!written) break;
            if (!cycle) {
                zox_delete(prefab);
                prefab = zox_tst_save_reconcile_prefab(world, 1, &child);
                zox_setv(child, SaveTestUlong, (ulong) 71);
                zox_link(world, child, SaveTestPrefabLink, anchor);
            }
            if (cycle == 50 && !save_tree_compact(world, path)) break;
            file = fopen(path, "rb");
            source = file ? save_tree_read(world, file) : 0;
            if (file) fclose(file);
            const entity actual = resolve_entity_id(world, socket_id);
            const entity actual_nested = resolve_entity_id(world, nested_id);
            const entity actual_dynamic = resolve_entity_id(world, dynamic_id);
            const entity introduced = source ? zox_get_child_by_id(world, source, zox_id(SaveTestDouble)) : 0;
            if (!source || resolve_entity_id(world, root_id) != source ||
                zox_get_children_count(world, source) != 3 ||
                !actual || zox_get_parent(world, actual) != source ||
                zox_get_link(world, actual, SavePrefabSource) != child ||
                !zox_has(actual, SaveTestUint) || zox_getv(actual, SaveTestUint) != 50 ||
                !zox_has(actual, SaveTestUlong) || zox_getv(actual, SaveTestUlong) != 71 ||
                !zox_is_linked(world, actual, SaveTestPrefabLink, anchor) ||
                !zox_has(actual, SaveTestInt) || zox_getv(actual, SaveTestInt) != 27 ||
                !actual_nested || zox_get_children_count(world, actual) != 1 ||
                zox_get_parent(world, actual_nested) != actual ||
                !actual_dynamic || zox_get_parent(world, actual_dynamic) != source ||
                !zox_is_linked(world, actual_dynamic, SaveTestPrefabLink, actual_nested) ||
                !introduced || zox_has(introduced, ID) || zox_getv(introduced, SaveTestDouble) != 7.5) break;
            deeper = actual_nested;
            byte chain = 1;
            for (size_t i = 0; i < sizeof(deeper_ids) / sizeof(*deeper_ids) && chain; i++) {
                const entity next = resolve_entity_id(world, deeper_ids[i]);
                chain = next && zox_get_children_count(world, deeper) == 1 &&
                    zox_get_parent(world, next) == deeper && zox_has(next, SaveTestFloat) &&
                    zox_getv(next, SaveTestFloat) == (float) (i + 2);
                deeper = next;
            }
            if (!chain || zox_get_children_count(world, deeper)) break;
        }
        zox_tst_check(cycle == 100, "prefab ownership, identities, defaults or links changed in cycle %d", cycle + 1);
    }
    if (source) zox_delete(source);
    zox_delete(prefab);
    zox_delete(anchor);
    remove(path);
}

static void zox_tst_save_prefab_removals_register(ecs* world) {
    zoxd_tag(SaveTestPrefabLink);
    zoxd_tag(SaveTestPrefabInit);
    zox_add(zox_id(SaveTestPrefabLink), Saved);
    zox_add(zox_id(SaveTestPrefabLink), SavedLink);
}

static int save_test_loading_seen;
static int save_test_loaded_seen;

static void zox_tst_save_prefab_initializer(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity root = it->entities[i];
        if (zox_has(root, Loading)) save_test_loading_seen++;
        else zox_set_parent(world, zox_new(), root);
    }
}

static void zox_tst_save_prefab_loaded(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity root = it->entities[i];
        const entity target = zox_get_link(world, root, SaveTestPrefabLink);
        save_test_loaded_seen += !zox_has(root, Loading) && target && zox_has(target, ID) &&
            zox_get_parent(world, target) == root && zox_get_children_count(world, root) == 1;
    }
}

static void zox_tst_save_prefab_publication(ecs* world) {
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "publication_prefab_fixture");
    zox_add(prefab, SaveTestPrefabInit);
    const entity slot = zox_tst_save_slot(world, prefab, "socket");
    zox_setv(slot, SaveTestInt, 18);
    const entity source = zox_ins(world, prefab);
    zox_add(source, Saver);
    assign_entity_id(world, source);
    const entity socket = zox_get_child_by_id(world, source, zox_id(SaveTestInt));
    FILE* file = tmpfile();
    byte wrote = 0;
    if (file && socket && assign_entity_id(world, socket)) {
        zox_link(world, source, SaveTestPrefabLink, socket);
        wrote = save_tree_write(world, source, file);
    }
    zox_delete(source);
    zox_on_add(zox_tst_save_prefab_initializer, [none] saves.SaveTestPrefabInit, [none] saves.Saver);
    zox_on_add(zox_tst_save_prefab_loaded, [none] saves.Loaded, [none] saves.SaveTestPrefabInit);
    if (file) rewind(file);
    const entity root = wrote ? save_tree_read(world, file) : 0;
    zox_tst_check(root && save_test_loading_seen == 1 && save_test_loaded_seen == 1,
        "prefab initialization ran outside Loading or Loaded preceded link reconciliation (%d/%d)",
        save_test_loading_seen, save_test_loaded_seen);
    if (root) zox_delete(root);
    if (file) fclose(file);
    zox_delete(prefab);
}

static void zox_tst_save_removed_slot_definition(ecs* world) {
    const char* path = zox_tst_path("retired-slot-definition.zox");
    remove(path);
    entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "slot_evolution_fixture");
    const entity slot = zox_tst_save_slot(world, prefab, "discontinued");
    zox_setv(slot, SaveTestInt, 41);
    const entity source = zox_ins(world, prefab);
    zox_add(source, Saver);
    const ulong root_id = assign_entity_id(world, source);
    const entity member = zox_get_child_by_id(world, source, zox_id(SaveTestInt));
    const ulong member_id = member ? assign_entity_id(world, member) : 0;
    byte recorded = member_id && save_journal_bind(world, source, path);
    if (recorded) {
        save_journal_state* state = zox_getv(source, SaveJournal);
        FILE* journal = zox_getv(source, FileLink);
        zox_setv(member, SaveTestInt, 72);
        recorded = save_journal_flush(world, source, journal, state);
        zox_setv(member, SaveTestInt, 41);
        zox_setv(member, SaveTestUint, 19);
        recorded = recorded && save_journal_flush(world, source, journal, state);
    }
    zox_delete(source);
    zox_delete(prefab);
    prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "slot_evolution_fixture");
    zox_tst_check(recorded, "could not record the discontinued slot and its reset");

    for (int cycle = 0; cycle < 2 && recorded; cycle++) {
        FILE* file = fopen(path, "rb");
        const entity root = file ? save_tree_read(world, file) : 0;
        if (file) fclose(file);
        const entity restored = resolve_entity_id(world, member_id);
        recorded = root && resolve_entity_id(world, root_id) == root && restored &&
            zox_get_parent(world, restored) == root && zox_get_children_count(world, root) == 1 &&
            !zox_has(restored, SaveTestInt) && zox_has(restored, SaveTestUint) &&
            zox_getv(restored, SaveTestUint) == 19;
        zox_tst_check(recorded, "discontinued slot replay %d had root %d, child %d, integer %d, unsigned %u",
            cycle, root != 0, restored != 0, restored && zox_has(restored, SaveTestInt),
            restored && zox_has(restored, SaveTestUint) ? zox_getv(restored, SaveTestUint) : 0);
        if (root) zox_delete(root);
        if (!cycle) recorded = recorded && save_tree_compact(world, path);
    }
    zox_tst_check(recorded, "removed slot definition lost the persistent member or retained a reset default");
    zox_delete(prefab);
    remove(path);
}

static void zox_tst_save_reconcile_conflict(ecs* world) {
    entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "slot_conflict_fixture");
    const entity slot = zox_tst_save_slot(world, prefab, "socket");
    zox_setv(slot, SaveTestInt, 12);
    const entity original = zox_ins(world, prefab);
    zox_add(original, Saver);
    const ulong root_id = assign_entity_id(world, original);
    const entity socket = zox_get_child_by_id(world, original, zox_id(SaveTestInt));
    const ulong socket_id = socket ? assign_entity_id(world, socket) : 0;
    FILE* file = tmpfile();
    const byte written = file && socket_id && save_tree_write(world, original, file);
    zox_delete(original);

    const entity occupied = zox_new();
    const byte collision = socket_id && restore_entity_id(world, occupied, socket_id);
    const int children_before = zox_count_types(SaveTestInt);
    const int loaded_before = zox_count_types(Loaded);
    if (file) rewind(file);
    const entity restored = written && collision ? save_tree_read(world, file) : 0;
    zox_tst_check(written && collision && !restored && !resolve_entity_id(world, root_id) &&
        resolve_entity_id(world, socket_id) == occupied && zox_count_types(SaveTestInt) == children_before &&
        zox_count_types(Loaded) == loaded_before,
        "prefab restore collision leaked its root or replaced an existing identity");
    if (restored) zox_delete(restored);
    zox_delete(occupied);
    zox_delete(prefab);

    prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "slot_conflict_fixture");
    const entity first = zox_tst_save_slot(world, prefab, "socket");
    const entity second = zox_tst_save_slot(world, prefab, "ambiguous_socket");
    zox_setv(first, SaveTestInt, 12);
    zox_setv(second, SaveTestInt, 13);
    zox_link(world, second, SavePrefabSource, first);
    const int ambiguous_before = zox_count_types(SaveTestInt);
    if (file) rewind(file);
    const entity ambiguous = written ? save_tree_read(world, file) : 0;
    zox_tst_check(written && !ambiguous && !resolve_entity_id(world, root_id) &&
        !resolve_entity_id(world, socket_id) && zox_count_types(SaveTestInt) == ambiguous_before &&
        zox_count_types(Loaded) == loaded_before, "ambiguous prefab slot attached a saved identity or leaked a child");
    if (ambiguous) zox_delete(ambiguous);
    if (file) fclose(file);
    zox_delete(prefab);
}

static void zox_tst_save_shared_slot_base(ecs* world, byte non_fragment) {
    const entity reusable = zox_new();
    zox_make_prefab(reusable);
    zox_set_name(reusable, "shared_slot_type");
    zox_setv(reusable, SaveTestInt, 12);
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "shared_slot_root");
    const entity left = zox_prefab_variant(world, reusable);
    const entity right = zox_prefab_variant(world, reusable);
    if (non_fragment) {
        zox_set_parent_non_fragment(world, left, prefab);
        zox_set_parent_non_fragment(world, right, prefab);
    } else {
        zox_set_parent(world, left, prefab);
        zox_set_parent(world, right, prefab);
    }
    zox_set_name(left, "left");
    zox_set_name(right, "right");
    zox_link(world, left, SavePrefabSource, left);
    zox_link(world, right, SavePrefabSource, right);
    const entity variant = zox_prefab_variant(world, prefab);
    zox_set_name(variant, "shared_slot_variant");
    const entity root = zox_ins(world, variant);
    zox_add(root, Saver);
    assign_entity_id(world, root);
    entity a = 0, b = 0;
    const byte found = save_tree_find_slot(world, root, left, &a) &&
        save_tree_find_slot(world, root, right, &b) && a && b;
    FILE* file = tmpfile();
    ulong a_id = 0, b_id = 0, dynamic_id = 0;
    byte wrote = 0;
    if (found && file) {
        a_id = assign_entity_id(world, a);
        b_id = assign_entity_id(world, b);
        zox_setv(a, SaveTestInt, 21);
        zox_setv(b, SaveTestInt, 46);
        const entity dynamic = zox_ins(world, reusable);
        zox_set_parent(world, dynamic, root);
        dynamic_id = assign_entity_id(world, dynamic);
        wrote = save_tree_write(world, root, file);
    }
    zox_delete(root);
    if (file) rewind(file);
    const entity restored = wrote ? save_tree_read(world, file) : 0;
    a = resolve_entity_id(world, a_id);
    b = resolve_entity_id(world, b_id);
    const entity dynamic = resolve_entity_id(world, dynamic_id);
    zox_tst_check(restored && a && b && a != b && zox_get_children_count(world, restored) == 3 &&
        dynamic && zox_get_parent(world, dynamic) == restored && !zox_get_link(world, dynamic, SavePrefabSource) &&
        zox_get_parent(world, a) == restored && zox_get_parent(world, b) == restored &&
        zox_get_link(world, a, SavePrefabSource) == left && zox_get_link(world, b, SavePrefabSource) == right &&
        zox_getv(a, SaveTestInt) == 21 && zox_getv(b, SaveTestInt) == 46,
        "variant mixed up siblings sharing a base (non-fragmenting=%u, found=%u, wrote=%u, loaded=%d)",
        non_fragment, found, wrote, restored != 0);
    if (restored) zox_delete(restored);
    if (file) fclose(file);
    zox_delete(variant);
    zox_delete(prefab);
    zox_delete(reusable);
}

static void zox_tst_save_incremental_slot_removal(ecs* world) {
    const char* path = zox_tst_path("removed-slot-journal.zox");
    remove(path);
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "incremental_slot_fixture");
    const entity slot = zox_tst_save_slot(world, prefab, "socket");
    zox_setv(slot, SaveTestInt, 44);
    const entity source = zox_ins(world, prefab);
    zox_add(source, Saver);
    const ulong root_id = assign_entity_id(world, source);
    const entity socket = zox_get_child_by_id(world, source, zox_id(SaveTestInt));
    ulong socket_id = 0;
    byte ok = socket && save_journal_bind(world, source, path);
    if (ok) {
        save_journal_state* state = zox_getv(source, SaveJournal);
        FILE* journal = zox_getv(source, FileLink);
        ok = save_journal_flush(world, source, journal, state);
        const long snapshot = state->committed;
        socket_id = assign_entity_id(world, socket);
        ok = ok && socket_id && save_journal_flush(world, source, journal, state) && state->committed > snapshot;
        const long adopted = state->committed;
        zox_modified(socket, SaveTestInt);
        ok = ok && save_journal_flush(world, source, journal, state) && state->committed == adopted;
        zox_delete(socket);
        ok = ok && save_journal_flush(world, source, journal, state) && state->committed > adopted;
    }
    zox_delete(source);
    for (int cycle = 0; cycle < 2 && ok; cycle++) {
        if (cycle) ok = save_tree_compact(world, path);
        FILE* file = ok ? fopen(path, "rb") : NULL;
        const entity restored = file ? save_tree_read(world, file) : 0;
        if (file) fclose(file);
        ok = restored && resolve_entity_id(world, root_id) == restored &&
            !resolve_entity_id(world, socket_id) && zox_get_children_count(world, restored) == 0;
        if (restored) zox_delete(restored);
    }
    zox_tst_check(ok, "unchanged slot appended bytes or journal removal resurrected a slot");
    zox_delete(prefab);
    remove(path);
}

static void zox_tst_save_moved_slot(ecs* world) {
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "moved_slot_fixture");
    const entity slot = zox_tst_save_slot(world, prefab, "socket");
    zox_setv(slot, SaveTestInt, 44);
    const entity source = zox_ins(world, prefab);
    zox_add(source, Saver);
    assign_entity_id(world, source);
    const entity socket = zox_get_child_by_id(world, source, zox_id(SaveTestInt));
    const ulong socket_id = socket ? assign_entity_id(world, socket) : 0;
    const entity carrier = zox_new();
    zox_set_parent_non_fragment(world, carrier, source);
    const ulong carrier_id = assign_entity_id(world, carrier);
    FILE* file = tmpfile();
    const byte wrote = file && socket_id &&
        zox_set_parent_non_fragment(world, socket, carrier) && save_tree_write(world, source, file);
    zox_delete(source);
    if (file) rewind(file);
    const entity root = wrote ? save_tree_read(world, file) : 0;
    const entity moved = resolve_entity_id(world, socket_id);
    const entity parent = resolve_entity_id(world, carrier_id);
    zox_tst_check(root && moved && parent && zox_get_parent(world, moved) == parent &&
        zox_get_parent(world, parent) == root && zox_get_children_count(world, root) == 1 &&
        zox_get_children_count(world, parent) == 1 && zox_has(moved, SaveTestInt) &&
        zox_getv(moved, SaveTestInt) == 44, "moved prefab slot lost its parent or revived its old instance");
    if (root) zox_delete(root);
    if (file) fclose(file);
    zox_delete(prefab);
}

static void zox_tst_save_legacy_slot_collision(ecs* world) {
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "legacy_slot_fixture");
    const entity slot = zox_tst_save_slot(world, prefab, "socket");
    const ulong root_id = 901, child_id = 902;
    save_tree_buffer frame = { 0 };
    FILE* file = tmpfile();
    const byte written = file && save_tree_put_id(&frame, root_id) &&
        save_tree_put_id(&frame, 0) && save_tree_put_path(world, &frame, prefab) &&
        save_tree_put_byte(&frame, save_tree_end) && save_tree_put_id(&frame, child_id) &&
        save_tree_put_id(&frame, root_id) && save_tree_put_path(world, &frame, slot) &&
        save_tree_put_byte(&frame, save_tree_end) && save_frame_write(file, frame.data, frame.length);
    free(frame.data);
    if (file) rewind(file);
    const entity legacy = written ? save_tree_read(world, file) : 0;
    zox_tst_check(written && !legacy && !resolve_entity_id(world, root_id) &&
        !resolve_entity_id(world, child_id), "ambiguous legacy slot replay did not fail cleanly");
    if (legacy) zox_delete(legacy);
    zox_unlink(world, slot, SavePrefabSource, slot);
    const entity instance = zox_ins(world, prefab);
    zox_add(instance, Saver);
    assign_entity_id(world, instance);
    iter children = zox_children(world, instance);
    entity generated = 0;
    if (zox_children_next(children)) {
        if (children.count) generated = children.entities[0];
        zox_children_end(children);
    }
    zox_tst_check(file && generated && assign_entity_id(world, generated) &&
        !save_tree_write(world, instance, file), "unmarked prefab child was serialized as dynamic");
    zox_delete(instance);
    if (file) fclose(file);
    zox_delete(prefab);
}

static void zox_tst_save_prefab_removals_check(ecs* world) {
    zox_tst_save_legacy_slot_collision(world);
    zox_tst_save_prefab_reconcile_check(world);
    zox_tst_save_removed_slot_definition(world);
    zox_tst_save_reconcile_conflict(world);
    zox_tst_save_shared_slot_base(world, 0);
    zox_tst_save_shared_slot_base(world, 1);
    zox_tst_save_incremental_slot_removal(world);
    zox_tst_save_moved_slot(world);
    zox_tst_save_prefab_publication(world);
    const char* path = zox_tst_path("removed-prefab.zox");
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "removed_prefab_fixture");
    const entity removed = zox_new();
    const entity kept = zox_new();
    assign_entity_id(world, removed);
    assign_entity_id(world, kept);
    zox_setv(prefab, SaveTestInt, 42);
    zox_add(prefab, SaveTestTag);
    zox_link(world, prefab, SaveTestPrefabLink, removed);
    zox_link(world, prefab, SaveTestPrefabLink, kept);
    const entity source = zox_ins(world, prefab);
    zox_add(source, Saver);
    assign_entity_id(world, source);
    zox_tst_check(zox_has(source, SaveTestInt) && zox_has(source, SaveTestTag) &&
        zox_is_linked(world, source, SaveTestPrefabLink, removed) &&
        zox_is_linked(world, source, SaveTestPrefabLink, kept), "prefab removal fixture has no copied defaults");
    zox_remove(source, SaveTestInt);
    zox_remove(source, SaveTestTag);
    zox_unlink(world, source, SaveTestPrefabLink, removed);
    zox_tst_check(!zox_is_linked(world, source, SaveTestPrefabLink, removed) &&
        zox_is_linked(world, source, SaveTestPrefabLink, kept), "fixture could not remove a copied relationship");
    FILE* file = fopen(path, "wb");
    const byte written = file && save_tree_write(world, source, file);
    if (file) fclose(file);
    zox_delete(source);
    zox_tst_check(written, "could not write the prefab removal snapshot");
    for (int cycle = 0; cycle < 2 && written; cycle++) {
        if (cycle) zox_tst_check(save_tree_compact(world, path), "could not compact the prefab removal snapshot");
        file = fopen(path, "rb");
        const entity root = file ? save_tree_read(world, file) : 0;
        if (file) fclose(file);
        zox_tst_check(root && !zox_has(root, SaveTestInt) && !zox_has(root, SaveTestTag),
            "removed prefab value or tag was resurrected");
        zox_tst_check(root && !zox_is_linked(world, root, SaveTestPrefabLink, removed) &&
            zox_is_linked(world, root, SaveTestPrefabLink, kept),
            "prefab relationship removal was lost, removed=%u kept=%u",
            root ? zox_is_linked(world, root, SaveTestPrefabLink, removed) : 0,
            root ? zox_is_linked(world, root, SaveTestPrefabLink, kept) : 0);
        if (root) zox_delete(root);
    }
    const entity managed = save_journal_load(world, path);
    zox_tst_check(managed != 0, "could not reopen the managed prefab fixture");
    if (managed) {
        save_journal_state* state = zox_getv(managed, SaveJournal);
        const long committed = state->committed;
        zox_unlink(world, managed, SaveTestPrefabLink, kept);
        zox_link(world, managed, SaveTestPrefabLink, kept);
        zox_tst_check(state->count &&
            save_journal_flush(world, managed, zox_getv(managed, FileLink), state) &&
            state->committed == committed, "an unchanged copied relationship appended another frame");
        zox_delete(managed);
    }
    zox_delete(prefab);
    zox_delete(removed);
    zox_delete(kept);
    remove(path);
}
