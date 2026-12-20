// adds a tag to every entity with T (not prefabs), after walking them: an add moves it to another table
void zox_each_add_id(ecs* world, entity with, entity tag) {
    entity_array_d* entities = create_entity_array_d(initial_dynamic_array_size);
    iter it = ecs_each_id(world, with);
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            if (!zox_is_prefab(it.entities[i])) {
                entity_array_d_add(entities, it.entities[i]);
            }
        }
    }
    for (size_t i = 0; i < entities->size; i++) {
        ecs_add_id(world, entities->data[i], tag);
    }
    dispose_entity_array_d(entities);
}

// the tables T's entities are spread over, and the entities: every multi threaded system runs once a table it
//  matches, so entities split over many tables (tags added and removed) cost each of their systems that many runs
int zox_each_tables(ecs* world, entity with, int* count) {
    int tables = 0;
    *count = 0;
    iter it = ecs_each_id(world, with);
    while (ecs_each_next(&it)) {
        tables++;
        *count += it.count;
    }
    return tables;
}
