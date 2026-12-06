// tst: hashmap_components, an owning hashmap component keeps its map through copies, moves and deletion
//  - set copies the caller's map, a clone is independent, table moves retain values, reset frees the old map
//  - repeated rounds are heap-checked on glibc and leak-checked by sanitizers
//  - run: bash bsh/tst.sh hashmap_components
zoxc_hashmap(hashmap_component_test, int)

void zox_components_tst_hashmaps(ecs* world) {
    zoxd_hashmap(hashmap_component_test);
}

static inline void zox_tst_hashmap_component_round(ecs* world) {
    const entity source = zox_new();
    hashmap_component_test input = { .value = create_int_hashmap(16) };
    int_hashmap_add(input.value, 10, 100);
    int_hashmap_add(input.value, 20, 200);
    zox_set_ptr(source, hashmap_component_test, input);
    dispose_hashmap_component_test(&input);
    const int_hashmap* copied = zox_getv(source, hashmap_component_test);
    zox_tst_check(copied && int_hashmap_get(copied, 10) == 100 && int_hashmap_get(copied, 20) == 200,
        "copying a hashmap component lost its values");

    int wrong = 0;
    for (int step = 0; step < zox_tst_move_entities; step++) {
        zox_tst_move_tags(world, source, step);
        const int_hashmap* moved = zox_getv(source, hashmap_component_test);
        wrong += !moved || int_hashmap_get(moved, 10) != 100 || int_hashmap_get(moved, 20) != 200;
    }
    zox_tst_check(!wrong, "[%i] table moves lost hashmap values", wrong);

    zox_clone(source);
    const entity clone = e;
    int_hashmap_remove(zox_get_mut(source, hashmap_component_test)->value, 10);
    const int_hashmap* cloned = zox_getv(clone, hashmap_component_test);
    zox_tst_check(cloned && int_hashmap_get(cloned, 10) == 100,
        "removing an original's key changed its clone");

    input = (hashmap_component_test) { .value = create_int_hashmap(8) };
    int_hashmap_add(input.value, 30, 300);
    zox_set_ptr(source, hashmap_component_test, input);
    dispose_hashmap_component_test(&input);
    copied = zox_getv(source, hashmap_component_test);
    zox_tst_check(copied && int_hashmap_get(copied, 30) == 300 && !int_hashmap_has(copied, 20),
        "resetting a hashmap component kept the old map or lost the new one");
    zox_delete(clone);
    zox_delete(source);
    zox_tst_check(!zox_alive(clone) && !zox_alive(source), "deleting hashmap components left their entities alive");
}

void zox_tst_hashmap_components_check(ecs* world) {
    zox_tst_move_heap_check(world, "hashmap_components", zox_tst_hashmap_component_round);
}
