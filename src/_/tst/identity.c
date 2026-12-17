static byte zox_tst_identity_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_identity_check(ecs* world) {
    const entity first = zox_new();
    const entity second = zox_new();
    zox_tst_check(!zox_has(first, ID), "an ordinary entity acquired an ID");
    zox_setv(second, ID, 0);
    zox_tst_check(!resolve_entity_id(world, 0) && !restore_entity_id(world, first, 0) &&
        !zox_has(first, ID), "zero was accepted as an identity");
    const ulong id = assign_entity_id(world, first);
    zox_tst_check(id && assign_entity_id(world, first) == id, "assignment did not preserve the ID");
    zox_add(first, Disabled);
    zox_tst_check(resolve_entity_id(world, id) == first &&
        !restore_entity_id(world, second, id) && zox_getv(second, ID) == 0,
        "an ID on a disabled entity could not prevent duplicate assignment");
    const ulong second_id = assign_entity_id(world, second);
    zox_tst_check(second_id && second_id != id, "assignment produced a duplicate");
    zox_tst_check(!restore_entity_id(world, first, second_id) &&
        zox_getv(first, ID) == id, "restore replaced an existing ID");
    zox_delete(first);
    const entity recreated = zox_new();
    zox_tst_check(recreated != first && !resolve_entity_id(world, id) &&
        restore_entity_id(world, recreated, id) && resolve_entity_id(world, id) == recreated,
        "could not restore the ID on a different runtime entity");

    entity prefab;
    {
        zox_prefab();
        prefab = e;
    }
    zox_tst_check(!assign_entity_id(world, prefab), "a prefab could acquire a persistent ID");
    // Even a prefab with an ID written directly must never pass it to instances.
    zox_setv(prefab, ID, UINT64_MAX);
    zox_tst_check(!resolve_entity_id(world, UINT64_MAX), "a prefab resolved as a persistent entity");
    zox_instance(prefab);
    const entity instance_a = e;
    {
        zox_instance(prefab);
        zox_tst_check(!zox_has(instance_a, ID) && !zox_has(e, ID), "an instance inherited a prefab ID");
        const ulong a = assign_entity_id(world, instance_a);
        const ulong b = assign_entity_id(world, e);
        zox_tst_check(a && b && a != b && a != UINT64_MAX && b != UINT64_MAX &&
            resolve_entity_id(world, a) == instance_a && resolve_entity_id(world, b) == e,
            "prefab instances did not acquire independent identities");
        zox_delete(e);
    }
    zox_delete(instance_a);
    zox_delete(prefab);
    zox_delete(second);
    zox_delete(recreated);
}

static void zox_tst_identity_scaling(ecs* world) {
    const int counts[] = { 128, 1024, 4096 };
    entity targets[4096];
    for (size_t sample = 0; sample < sizeof(counts) / sizeof(counts[0]); sample++) {
        const int count = counts[sample];
        for (int i = 0; i < count; i++) targets[i] = zox_new();
        const double start = get_time_ms();
        for (int i = 0; i < count; i++) assign_entity_id(world, targets[i]);
        const double assigned = get_time_ms();
        int resolved = 0;
        for (int i = 0; i < count; i++) {
            resolved += resolve_entity_id(world, zox_getv(targets[i], ID)) == targets[i];
        }
        const double finished = get_time_ms();
        zox_log("[metric] persistent IDs [%i]: assign %.3f ms, resolve %.3f ms",
            count, assigned - start, finished - assigned);
        zox_tst_check(resolved == count, "only [%i/%i] persistent IDs resolved uniquely", resolved, count);
        for (int i = 0; i < count; i++) zox_delete(targets[i]);
    }
}
