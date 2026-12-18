// Every member of a persisted branch needs an identity, including the owning Saver.
// Nested Savers establish their own file boundary.
entity save_tree_owner(ecs* world, entity target) {
    while (zox_alive(target) && !zox_is_prefab(target)) {
        const ID* identity = zox_get(target, ID);
        if (!identity || !identity->value) return 0;
        if (zox_has(target, Saver)) return target;
        target = zox_get_parent(world, target);
    }
    return 0;
}

static byte save_detail_level(ecs* world, entity target) {
    const SaveLod* detail = zox_get(target, SaveLod);
    return detail ? detail->value : 0;
}

// A Saver's detail level is compared with the saved definition's minimum detail level.
// A component outside the current level is omitted from updates, not treated as removed.
static byte save_definition_eligible(ecs* world, entity root, entity definition, byte all_detail) {
    if (!zox_alive(root) || !zox_alive(definition) || !zox_has(definition, Saved)) return 0;
    if (all_detail) return 1;
    const SaveLod* minimum = zox_get(definition, SaveLod);
    if (!minimum || !minimum->value) return 1;
    return save_detail_level(world, root) >= minimum->value;
}

byte save_definition_at_lod(ecs* world, entity root, entity definition) {
    return save_definition_eligible(world, root, definition, 0);
}

// A child made under a persistent tree (an identified parent, or one waiting for its ID) waits for its own ID
//  - spawn functions call it, so gameplay decides what persists; others (npcs) stay unidentified
void save_identify_child(ecs* world, entity child, entity parent) {
    const ID* id = zox_get(parent, ID);
    if ((id && id->value) || zox_has(parent, SaveIdentify)) {
        zox_add(child, SaveIdentify);
    }
}
