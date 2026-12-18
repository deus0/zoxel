zox_tag(SaveTestPrefabLink);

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
    const entity retired = zox_tst_save_slot(world, prefab, "retired_socket");
    zox_add(retired, SaveTestTag);
    return prefab;
}

static void zox_tst_save_prefab_reconcile_check(ecs* world) {
    const char* path = zox_tst_path("reconciled-prefab.zox");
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
                !zox_has(actual, SaveTestInt) || zox_getv(actual, SaveTestInt) != 27 ||
                !actual_nested || zox_get_children_count(world, actual) != 1 ||
                zox_get_parent(world, actual_nested) != actual ||
                !actual_dynamic || zox_get_parent(world, actual_dynamic) != source ||
                !zox_is_linked(world, actual_dynamic, SaveTestPrefabLink, actual_nested) ||
                !introduced || zox_has(introduced, ID) || zox_getv(introduced, SaveTestDouble) != 7.5) break;
        }
        zox_tst_check(cycle == 100, "prefab ownership, identities, defaults or links changed in cycle %d", cycle + 1);
    }
    if (source) zox_delete(source);
    zox_delete(prefab);
    remove(path);
}

static void zox_tst_save_prefab_removals_register(ecs* world) {
    zoxd_tag(SaveTestPrefabLink);
    zox_add(zox_id(SaveTestPrefabLink), Saved);
    zox_add(zox_id(SaveTestPrefabLink), SavedLink);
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
    const entity prefab = zox_new();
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
    if (file) rewind(file);
    const entity restored = written && collision ? save_tree_read(world, file) : 0;
    zox_tst_check(written && collision && !restored && !resolve_entity_id(world, root_id) &&
        resolve_entity_id(world, socket_id) == occupied,
        "prefab restore collision leaked its root or replaced an existing identity");
    if (restored) zox_delete(restored);
    zox_delete(occupied);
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
    ulong a_id = 0, b_id = 0;
    byte wrote = 0;
    if (found && file) {
        a_id = assign_entity_id(world, a);
        b_id = assign_entity_id(world, b);
        zox_setv(a, SaveTestInt, 21);
        zox_setv(b, SaveTestInt, 46);
        wrote = save_tree_write(world, root, file);
    }
    zox_delete(root);
    if (file) rewind(file);
    const entity restored = wrote ? save_tree_read(world, file) : 0;
    a = resolve_entity_id(world, a_id);
    b = resolve_entity_id(world, b_id);
    zox_tst_check(restored && a && b && a != b && zox_get_children_count(world, restored) == 2 &&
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

static void zox_tst_save_prefab_removals_check(ecs* world) {
    zox_tst_save_prefab_reconcile_check(world);
    zox_tst_save_removed_slot_definition(world);
    zox_tst_save_reconcile_conflict(world);
    zox_tst_save_shared_slot_base(world, 0);
    zox_tst_save_shared_slot_base(world, 1);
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
