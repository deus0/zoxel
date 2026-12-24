// what casts for an entity: its raycaster, else itself (an XR hand)
static inline entity raycaster_of(ecs* world, entity e) {
    const entity raycaster = zox_valid(e) ? zox_get_link(world, e, RaycasterLink) : 0;
    return zox_valid(raycaster) ? raycaster : e;
}

// who a caster casts for: its character (its ray passes through it), else itself
static inline entity raycast_owner(ecs* world, entity caster) {
    const entity character = zox_get_link(world, caster, CharacterLink);
    return zox_valid(character) ? character : caster;
}

// an entity's ray, NULL if it casts none
static inline const RaycastVoxelData* raycast_of(ecs* world, entity e) {
    const entity caster = raycaster_of(world, e);
    return zox_valid(caster) ? zox_get(caster, RaycastVoxelData) : NULL;
}

static inline float raycast_range_of(ecs* world, entity e) {
    const entity caster = raycaster_of(world, e);
    const RaycastRange* range = zox_valid(caster) ? zox_get(caster, RaycastRange) : NULL;
    return range ? range->value : 0;
}
