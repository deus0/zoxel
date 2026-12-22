// A region generating: core Generating added as it's spawned to generate (its streamers), each module's work counted
//  - an observer in each module on Generating added to a Region adds its own work tag (GenerateMountains) and 1 to
//    its GenerateCounter (generate_steps_begin)
//  - its system queries its tag with Region, and ends it with generate_step_end: the last at 0 removes Generating
//  - no module knows the order or which is last; one that must wait excludes the earlier module's tag in its query
//    (towns: !GenerateMountains)

// an observer's regions (Generating added, [out] GenerateCounter its first field): each its work tag, counted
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

// a module's work done: its tag gone, 1 off the counter, and at 0 Generating gone (the region is done)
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
