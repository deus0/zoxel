// a generator's work: its own tag (GenerateTilemap, its system's filter) and core Generating (busy: what waits on any
//  generator looks at that, it knows no module's tags); generate_end when its system is done
void generate_begin(ecs* world, entity e, entity tag) {
    zox_add_id(e, tag);
    zox_add(e, Generating);
}

void generate_end(ecs* world, entity e, entity tag) {
    zox_remove_id(e, tag);
    zox_remove(e, Generating);
}

// Work by several modules on one entity (a region, a tunk, a chunk), counted (doc/plans/generate_steps.md):
//  - core Generating added when it's to be made; an observer in each module on Generating added to its kind adds that
//    module's work tag (GenerateMountains) and 1 to its GenerateCounter (generate_steps_begin)
//  - its system queries its tag with the kind, and ends it with generate_step_end: the last at 0 removes Generating
//  - counted by none, core removes it at once (generate_counter_set_event)
//  - no module knows the order or which is last; one that must wait excludes the earlier module's tag in its query
//    (towns: !GenerateMountains)

// an observer's rows (Generating added, [out] GenerateCounter its first field): each its work tag, counted
void generate_steps_begin(iter* it, entity tag) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        counter->value++;   // before the add: added at once (not deferred) it moves the entity
        zox_add_id(e, tag);
    }
}

// a module's work done: its tag gone, 1 off the counter, and at 0 Generating gone (the entity is done)
void generate_step_end(ecs* world, entity e, entity tag, GenerateCounter* counter) {
    if (counter->value) {
        counter->value--;
    }
    const byte done = !counter->value;
    zox_remove_id(e, tag);
    if (done) {
        zox_remove(e, Generating);
    }
}

// Core ends a Generating at a count of 0, one no module counted too (a realm in a game with no steps for it):
//  - the modules' observers count in no set order beside this one, so it only notes the counter as set: that set event
//    merges once every observer of the add has run, and reads the full count
void generating_added_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_modified(it->entities[i], GenerateCounter);
    }
}

// (its observer has no Generating term: a tag term of an OnSet observer fires on the tag added too, before the count)
void generate_counter_set_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(GenerateCounter, counter);
        if (!counter->value && zox_has(it->entities[i], Generating)) {
            zox_remove(it->entities[i], Generating);
        }
    }
}

#ifdef zox_tests
// a fixture generating from a module's work on: Generating added, its modules' observers add their work at once (a
//  test runs immediate), then the earlier work (done) ended as its system would
void zox_tst_generate_from(ecs* world, entity e, const entity* done, byte done_count) {
    zox_setv(e, GenerateCounter, 0);
    zox_add(e, Generating);
    for (byte i = 0; i < done_count; i++) {
        if (zox_has_id(e, done[i])) {
            generate_step_end(world, e, done[i], zox_getm(e, GenerateCounter));
        }
    }
}
#endif
