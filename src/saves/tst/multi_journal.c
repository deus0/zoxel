static uint save_group_loaded_events;
static uint save_group_ready_events;

static void zox_tst_save_group_loaded(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        save_group_loaded_events++;
        const entity root = it->entities[i];
        const entity other = zox_get_link(world, root, SaveTestTreeLink);
        if (other && zox_has(other, SaveJournal) && zox_get_link(world, other, SaveTestTreeLink) == root) {
            save_group_ready_events++;
        }
    }
}

static void zox_tst_save_journal_group_check(ecs* world) {
    const char* first_path = zox_tst_path("first.zox");
    const char* second_path = zox_tst_path("second.zox");
    const char* absent_path = zox_tst_path("missing.zox");
    remove(absent_path);
    const entity first = zox_new();
    const entity second = zox_new();
    const entity expired = zox_new();
    const entity branch = zox_new();
    const entity removed = zox_new();
    zox_add(first, Saver);
    zox_add(second, Saver);
    const ulong first_id = assign_entity_id(world, first);
    const ulong second_id = assign_entity_id(world, second);
    const ulong expired_id = assign_entity_id(world, expired);
    zox_set_parent(world, branch, second);
    zox_set_parent(world, removed, branch);
    const ulong branch_id = assign_entity_id(world, branch);
    const ulong removed_id = assign_entity_id(world, removed);
    zox_link(world, first, SaveTestTreeLink, expired);
    zox_link(world, first, SaveTestTreeLink, second);
    zox_link(world, second, SaveTestTreeLink, first);
    zox_link(world, second, SaveTestTreeLink, removed);
    FILE* a = fopen(first_path, "wb");
    FILE* b = fopen(second_path, "wb");
    byte wrote = a && b && save_tree_write(world, first, a) && save_tree_write(world, second, b);
    if (wrote) {
        zox_unlink(world, first, SaveTestTreeLink, expired);
        const entity definition = zox_id(SaveTestTreeLink);
        wrote = save_tree_append_fields(world, a, first, &definition, 1) &&
            save_tree_append_removal(b, branch_id);
    }
    if (a) fclose(a);
    if (b) fclose(b);
    zox_delete(expired);
    zox_delete(first);
    zox_delete(second);
    zox_tst_check(wrote, "could not prepare mutually linked journal fixtures");
    if (!wrote) return;

    zox_on_add(zox_tst_save_group_loaded, [none] saves.Loaded, [none] saves.SaveJournal);
    const char* missing[] = { first_path, absent_path };
    entity roots[2];
    zox_tst_check(!save_journal_load_many(world, missing, 2, roots) &&
        !roots[0] && !roots[1] && !resolve_entity_id(world, first_id) && !save_group_loaded_events,
        "a failed group load published a partial tree");
    const char* paths[] = { first_path, second_path };
    zox_tst_check(save_journal_load_many(world, paths, 2, roots), "mutually linked journals could not be loaded");
    if (roots[0] && roots[1]) {
        zox_tst_check(resolve_entity_id(world, first_id) == roots[0] &&
            resolve_entity_id(world, second_id) == roots[1] &&
            zox_get_link(world, roots[0], SaveTestTreeLink) == roots[1] &&
            zox_get_link(world, roots[1], SaveTestTreeLink) == roots[0] &&
            !zox_get_link_index(world, roots[0], SaveTestTreeLink, 1) &&
            !zox_get_link_index(world, roots[1], SaveTestTreeLink, 1) &&
            !resolve_entity_id(world, branch_id) && !resolve_entity_id(world, removed_id) &&
            !resolve_entity_id(world, expired_id),
            "a final cyclic link was missing or an obsolete target survived");
        zox_tst_check(save_group_loaded_events == 2 && save_group_ready_events == 2,
            "Loaded observers saw unresolved links or unowned files");
    }
    if (roots[0]) zox_delete(roots[0]);
    if (roots[1]) zox_delete(roots[1]);
    const char* reversed[] = { second_path, first_path };
    zox_tst_check(save_journal_load_many(world, reversed, 2, roots) &&
        resolve_entity_id(world, second_id) == roots[0] &&
        resolve_entity_id(world, first_id) == roots[1] &&
        save_group_loaded_events == 4 && save_group_ready_events == 4,
        "cyclic link replay depended on journal order");
    if (roots[0]) zox_delete(roots[0]);
    if (roots[1]) zox_delete(roots[1]);
    remove(first_path);
    remove(second_path);
}
