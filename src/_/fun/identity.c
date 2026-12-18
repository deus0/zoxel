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

// Its own random numbers (splitmix64): rand() is world generation's, reseeded by each realm's seed, so it gave a realm
//  the same IDs every session (a continued game's new members took ones its journal already had), and drawing
//  from it changed what generation made. Seeded once a run, from the time and an address.
static ulong entity_id_random_state = 0;

static ulong entity_id_random() {
    if (!entity_id_random_state) {
        entity_id_random_state = ((ulong) time(NULL) << 21) ^ (ulong) clock() ^ (ulong) (size_t) &entity_id_random_state;
    }
    ulong z = (entity_id_random_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

// Assign on demand; callers that have a saved identity use restore_entity_id.
ulong assign_entity_id(ecs* world, entity target) {
    if (!zox_alive(target) || ecs_is_stage(world) ||
        ecs_stage_is_readonly(world) || zox_is_prefab(target)) return 0;
    const ID* current = zox_get(target, ID);
    if (current && current->value) return current->value;
    ulong id;
    do {
        id = entity_id_random();
    } while (!restore_entity_id(world, target, id));
    return id;
}
