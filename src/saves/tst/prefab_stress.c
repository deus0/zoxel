static size_t zox_tst_save_tree_size(ecs* world, entity root) {
    size_t size = 1;
    iter children = zox_children(world, root);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            size += zox_tst_save_tree_size(world, children.entities[i]);
        }
    }
    return size;
}

static void zox_tst_save_prefab_stress_check(ecs* world) {
    enum { groups = 512 };
    const byte legacy = getenv("zox_save_prefab_stress_legacy") != NULL;
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "stress_prefab");
    const entity slot = zox_tst_save_slot(world, prefab, "socket");
    const entity nested = zox_tst_save_slot(world, slot, "nested");
    zox_setv(slot, SaveTestInt, 12);
    zox_setv(nested, SaveTestUint, 81);
    if (legacy) {
        zox_unlink(world, slot, SavePrefabSource, slot);
        zox_unlink(world, nested, SavePrefabSource, nested);
    }
    const entity source = zox_new();
    zox_add(source, Saver);
    zox_setv(source, ID, (ulong) 1);
    byte complete = 1;
    for (int i = 0; i < groups && complete; i++) {
        const entity instance = zox_ins(world, prefab);
        zox_set_parent(world, instance, source);
        const entity socket = zox_get_child_by_id(world, instance, zox_id(SaveTestInt));
        const entity inner = socket ? zox_get_child_by_id(world, socket, zox_id(SaveTestUint)) : 0;
        complete = socket && inner;
        if (!complete) break;
        const ulong identity = (ulong) i * 4 + 2;
        zox_setv(instance, ID, identity);
        zox_setv(socket, ID, identity + 1);
        zox_setv(inner, ID, identity + 2);
        zox_setv(socket, SaveTestInt, i);
        const entity dynamic = zox_new();
        zox_set_parent(world, dynamic, instance);
        zox_setv(dynamic, ID, identity + 3);
        zox_link(world, dynamic, SaveTestPrefabLink, inner);
    }
    FILE* file = tmpfile();
    const size_t before = zox_tst_save_tree_size(world, source);
    const byte wrote = complete && file && save_tree_write(world, source, file);
    const long bytes = wrote ? ftell(file) : 0;
    zox_delete(source);
    if (file) rewind(file);
    const double start = get_time_ms();
    const entity restored = wrote ? save_tree_read(world, file) : 0;
    const double elapsed = get_time_ms() - start;
    if (file) fclose(file);
    const size_t after = restored ? zox_tst_save_tree_size(world, restored) : 0;
    int verified = 0;
    for (int i = 0; restored && i < groups; i++) {
        const ulong identity = (ulong) i * 4 + 2;
        const entity instance = resolve_entity_id(world, identity);
        const entity socket = resolve_entity_id(world, identity + 1);
        const entity inner = resolve_entity_id(world, identity + 2);
        const entity dynamic = resolve_entity_id(world, identity + 3);
        verified += instance && socket && inner && dynamic &&
            zox_get_parent(world, instance) == restored &&
            zox_get_parent(world, socket) == instance && zox_get_parent(world, inner) == socket &&
            zox_get_parent(world, dynamic) == instance && zox_has(socket, SaveTestInt) &&
            zox_getv(socket, SaveTestInt) == i && zox_is_linked(world, dynamic, SaveTestPrefabLink, inner);
    }
    zox_log("[metric] prefab stress legacy=%u groups=%d entities_before=%zu entities_after=%zu bytes=%ld load_ms=%.3f peak_kib=%ld",
        legacy, groups, before, after, bytes, elapsed, save_stress_peak_kib());
    zox_tst_check(verified == groups && before == groups * 4 + 1 &&
        (legacy ? after > before : after == before),
        "prefab stress restored %d/%d identified branches and %zu/%zu entities", verified, groups, after, before);
    if (restored) zox_delete(restored);
    zox_delete(prefab);
}
