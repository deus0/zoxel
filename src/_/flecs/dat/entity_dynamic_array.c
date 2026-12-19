zoxel_dynamic_array(entity)
create_array_d_has(entity)
// every entity with an id (not prefabs), to change them after: an immediate system that moves entities (adds,
//  removes) can't while it iterates their table, so it has no query and collects them first, as many as there are
//  - the caller disposes it (dispose_entity_array_d)
entity_array_d* zox_each_collect(ecs* world, entity id) {
    entity_array_d* collected = create_entity_array_d(initial_dynamic_array_size);
    iter it = zox_each_id(world, id);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (!ecs_has_id(world, it.entities[i], EcsPrefab)) {
                entity_array_d_add(collected, it.entities[i]);
            }
        }
    }
    return collected;
}

// a parent's children with an id, as many as it has (a realm's items: hundreds, more as its realm grows)
//  - the caller disposes it (dispose_entity_array_d)
entity_array_d* zox_children_collect(ecs* world, entity parent, entity id) {
    entity_array_d* collected = create_entity_array_d(initial_dynamic_array_size);
    if (!ecs_is_alive(world, parent)) {
        return collected;
    }
    iter it = zox_children(world, parent);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (ecs_has_id(world, it.entities[i], id)) {
                entity_array_d_add(collected, it.entities[i]);
            }
        }
    }
    return collected;
}
