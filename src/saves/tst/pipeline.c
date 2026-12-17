static entity save_pipeline_root;
static entity save_pipeline_child;
static ulong save_pipeline_id;
static long save_pipeline_offset;
static FILE* save_pipeline_file;
static FILE* save_pipeline_readonly;
static int save_pipeline_phase;

static void zox_tst_save_pipeline_on_saving(iter* it) {
    zox_sys_world();
    if (save_pipeline_phase != 4) return;
    for (int i = 0; i < it->count; i++) {
        if (it->entities[i] == save_pipeline_root) zox_setv(save_pipeline_child, SaveTestInt, 24);
    }
}

static byte zox_tst_save_journal_pipeline_ready(ecs* world) {
    zox_tst_progress(save_pipeline_phase);
    if (!save_pipeline_phase) {
        const char* path = zox_tst_path("pipeline.zox");
        remove(path);
        save_pipeline_root = zox_new();
        save_pipeline_child = zox_new();
        zox_add(save_pipeline_root, Saver);
        zox_set_parent(world, save_pipeline_child, save_pipeline_root);
        assign_entity_id(world, save_pipeline_root);
        save_pipeline_id = assign_entity_id(world, save_pipeline_child);
        zox_setv(save_pipeline_child, SaveTestInt, 1);
        zox_setv(save_pipeline_child, SaveTestFloat, 1.0f);
        zox_setv(zox_id(SaveTestFloat), SaveLod, 1);
        zox_setv(save_pipeline_root, SaveLod, 1);
        zox_add(save_pipeline_child, SaveTestTag);
        const byte bound = save_journal_bind(world, save_pipeline_root, path);
        zox_tst_check(bound, "could not bind an ECS journal");
        if (!bound) return 1;
        save_pipeline_file = zox_getv(save_pipeline_root, FileLink);
        zox_on_add(zox_tst_save_pipeline_on_saving, [none] saves.Saving, [none] saves.SaveJournal);
        const entity other = zox_new();
        zox_add(other, Saver);
        assign_entity_id(world, other);
        zox_tst_check(!save_journal_bind(world, other, path), "two ECS roots acquired the same journal");
        zox_delete(other);
        save_pipeline_phase++;
        return 0;
    }
    const entity root = save_pipeline_root;
    const entity child = save_pipeline_child;
    save_journal_state* state = zox_getv(root, SaveJournal);
    if (save_pipeline_phase == 1) {
        if (zox_has(root, SaveDirty)) return 0;
        save_pipeline_offset = state->committed;
        zox_tst_check(save_pipeline_offset > 0, "initial snapshot was not committed by the system");
        zox_setv(child, SaveTestInt, 1);
        zox_setv(root, SaveLod, 0);
        zox_setv(child, SaveTestFloat, 9.0f);
        save_pipeline_phase++;
        return 0;
    }
    if (save_pipeline_phase == 2) {
        if (zox_has(root, SaveDirty)) return 0;
        zox_tst_check(state->committed == save_pipeline_offset && state->count == 1,
            "excluded detail wrote data or its pending change was discarded");
        zox_setv(root, SaveLod, 1);
        zox_setv(child, SaveTestInt, 22);
        zox_setv(child, SaveTestInt, 23);
        zox_remove(child, SaveTestTag);
        zox_link(world, child, SaveTestTreeLink, root);
        zox_link(world, child, SaveTestTreeLink, child);
        zox_tst_check(state->count == 4 && zox_has(root, SaveDirty),
            "field observers did not coalesce entity and definition changes");
        save_pipeline_readonly = fopen(zox_tst_path("pipeline.zox"), "rb");
        zox_tst_check(save_pipeline_readonly != NULL, "could not open the failed-write fixture");
        zox_getm(root, FileLink)->value = save_pipeline_readonly;
        save_pipeline_phase++;
        return 0;
    }
    if (save_pipeline_phase == 3) {
        zox_tst_check(zox_has(root, SaveDirty) && state->count == 4 && state->failed &&
            state->committed == save_pipeline_offset, "failed persistence cleared dirty state");
        if (save_pipeline_readonly) fclose(save_pipeline_readonly);
        save_pipeline_readonly = NULL;
        zox_tst_check(fwrite("ZO", 1, 2, save_pipeline_file) == 2,
            "could not simulate bytes left by a failed append");
        zox_getm(root, FileLink)->value = save_pipeline_file;
        save_pipeline_phase++;
        return 0;
    }
    if (zox_has(root, SaveDirty)) return 0;
    if (save_pipeline_phase == 4) {
        zox_tst_check(!state->count && state->committed > save_pipeline_offset,
            "a retry did not commit its pending changes");
        save_pipeline_offset = state->committed;
        save_pipeline_phase++;
        return 0;
    }
    if (save_pipeline_phase == 5) {
        zox_setv(child, SaveTestInt, 99);
        zox_setv(child, SaveTestInt, 24);
        zox_modified(child, SaveTestFloat);
        zox_unlink(world, child, SaveTestTreeLink, root);
        zox_unlink(world, child, SaveTestTreeLink, child);
        zox_link(world, child, SaveTestTreeLink, child);
        zox_link(world, child, SaveTestTreeLink, root);
        zox_tst_check(zox_has(root, SaveDirty), "the equal-value fixture did not notify the saver");
        save_pipeline_phase++;
        return 0;
    }
    zox_tst_check(state->committed == save_pipeline_offset,
        "equal committed values appended to the journal");
    return 1;
}

static void zox_tst_save_journal_pipeline_check(ecs* world) {
    const char* path = zox_tst_path("pipeline.zox");
    if (save_pipeline_readonly) fclose(save_pipeline_readonly);
    if (save_pipeline_file) {
        zox_getm(save_pipeline_root, FileLink)->value = save_pipeline_file;
    }
    zox_delete(save_pipeline_root);
    zox_remove(zox_id(SaveTestFloat), SaveLod);
    FILE* file = fopen(path, "rb");
    zox_tst_check(file != NULL, "owned journal did not survive closing its root");
    if (file) {
        const entity loaded = save_tree_read(world, file);
        const entity child = resolve_entity_id(world, save_pipeline_id);
        zox_tst_check(loaded && child && !zox_has(child, SaveTestTag) &&
            zox_getv(child, SaveTestInt) == 24 && zox_getv(child, SaveTestFloat) == 9.0f &&
            zox_is_linked(world, child, SaveTestTreeLink, loaded) &&
            zox_is_linked(world, child, SaveTestTreeLink, child),
            "observer-driven changes did not survive replay");
        rewind(file);
        size_t frames = 0;
        byte* payload;
        size_t length;
        enum save_frame_result result;
        while ((result = save_frame_read(file, &payload, &length)) == save_frame_ready) {
            frames++;
            free(payload);
        }
        zox_tst_check(result == save_frame_end && frames == 2,
            "the snapshot and dirty flush did not produce exactly two complete frames");
        if (loaded) zox_delete(loaded);
        fclose(file);
    }
    remove(path);
}
