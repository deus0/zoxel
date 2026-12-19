// tst: save_identify_batch, save_identify_system gives every waiting member its ID the frame it asks, however many
//  - 1000 children of an identified root asking (SaveIdentify), and a prefab asking (a prefab can't have one)
//  - the next frame: every child has its own nonzero ID, none still asks; the prefab still asks, without an ID
//  - antithesis: a 256 batch (the old fixed array) leaves 744 asking after a frame
#define zox_tst_identify_batch_count 1000
entity zox_tst_identify_batch_root = 0;
entity zox_tst_identify_batch_prefab = 0;
int zox_tst_identify_batch_frames = 0;

byte zox_tst_save_identify_batch_ready(ecs* world) {
    if (!zox_tst_identify_batch_frames++) {
        zox_tst_identify_batch_root = zox_new();
        assign_entity_id(world, zox_tst_identify_batch_root);
        for (int i = 0; i < zox_tst_identify_batch_count; i++) {
            const entity child = zox_new();
            zox_set_parent(world, child, zox_tst_identify_batch_root);
            zox_add(child, SaveIdentify);
        }
        zox_tst_identify_batch_prefab = zox_new();
        zox_make_prefab(zox_tst_identify_batch_prefab);
        zox_add(zox_tst_identify_batch_prefab, SaveIdentify);
    }
    return zox_tst_identify_batch_frames > 2;    // asked, then a frame of the save phase
}

void zox_tst_save_identify_batch_check(ecs* world) {
    entity_array_d* children = create_entity_array_d(zox_tst_identify_batch_count);
    iter it = zox_children(world, zox_tst_identify_batch_root);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            entity_array_d_add(children, it.entities[i]);
        }
    }
    int identified = 0, asking = 0, repeats = 0;
    for (size_t i = 0; i < children->size; i++) {
        const ID* id = zox_get(children->data[i], ID);
        const ulong value = id ? id->value : 0;
        identified += value != 0;
        asking += zox_has(children->data[i], SaveIdentify);
        // its ID is its own: it resolves to it
        repeats += value && resolve_entity_id(world, value) != children->data[i];
    }
    zox_tst_check(children->size == zox_tst_identify_batch_count && identified == zox_tst_identify_batch_count && !asking,
        "[%i] of [%zu] children identified, [%i] still asking after a frame", identified, children->size, asking);
    zox_tst_check(!repeats, "[%i] children's IDs aren't their own", repeats);
    const ID* prefab_id = zox_get(zox_tst_identify_batch_prefab, ID);
    zox_tst_check(zox_has(zox_tst_identify_batch_prefab, SaveIdentify) && !(prefab_id && prefab_id->value),
        "the prefab gave up asking or got an ID (it can't have one, it asks again)");
    dispose_entity_array_d(children);
    zox_delete(zox_tst_identify_batch_root);
    zox_delete(zox_tst_identify_batch_prefab);
}
