// tst: ui3_many_elements, a canvas3 holds any number of elements: gather finds all 600 of them, past the old 512 cap

static byte zox_tst_ui3_many_elements_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_ui3_many_elements_check(ecs* world) {
    const entity canvas = zox_new();
    entity_array_d* elements = create_entity_array_d(initial_dynamic_array_size);
    for (int i = 0; i < 600; i++) {
        const entity child = zox_new();
        zox_add(child, Element3);
        zox_setv(child, Layer, i % 8);
        zox_set_parent_non_fragment(world, child, canvas);
    }
    canvas3_gather(world, canvas, elements);
    zox_tst_check(elements->size == 600, "gather found [%i] of 600 elements", (int) elements->size);
    dispose_entity_array_d(elements);
}
