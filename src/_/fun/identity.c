// Persistent identities are resolved against live entities in this world.
entity resolve_entity_id(ecs* world, ulong id) {
    if (!id) return 0;
    iter it = zox_each(world, ID);
    while (zox_each_next(it)) {
        const ID* ids = ecs_field(&it, ID, 0);
        for (int i = 0; i < it.count; i++) {
            if (ids[i].value == id && !zox_is_prefab(it.entities[i])) {
                const entity found = it.entities[i];
                ecs_iter_fini(&it);
                return found;
            }
        }
    }
    return 0;
}

// Identity writes need immediate visibility for subsequent uniqueness checks.
byte restore_entity_id(ecs* world, entity target, ulong id) {
    if (!id || !zox_alive(target) || ecs_is_stage(world) ||
        ecs_stage_is_readonly(world) || zox_is_prefab(target)) return 0;
    const ID* current = zox_get(target, ID);
    if (current && current->value) return current->value == id;
    if (resolve_entity_id(world, id)) return 0;
    zox_setv(target, ID, id);
    return 1;
}

// Assign on demand; callers that have a saved identity use restore_entity_id.
ulong assign_entity_id(ecs* world, entity target) {
    if (!zox_alive(target) || ecs_is_stage(world) ||
        ecs_stage_is_readonly(world) || zox_is_prefab(target)) return 0;
    const ID* current = zox_get(target, ID);
    if (current && current->value) return current->value;
    ulong id;
    do {
        id = 0;
        // Take 15 bits per draw to support implementations with RAND_MAX == 32767.
        for (int i = 0; i < 5; i++) {
            id = (id << 15) | ((uint) rand() & 0x7fffu);
        }
    } while (!restore_entity_id(world, target, id));
    return id;
}
