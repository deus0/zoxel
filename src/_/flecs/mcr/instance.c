#include "entity_interface.c"

// #define zox_ins(prefab) ecs_new_w_pair(world, EcsIsA, prefab)

// A prefab of a prefab: made a prefab first, then its base (zox_prefab_variant), an instance made a
//  prefab afterwards didn't pass on non fragmenting children (the player's slots, tst prefab_variants)
#define zox_prefab_child(prefab)\
    entity e = zox_prefab_variant(world, prefab);

#define zox_clone(prefab)\
    entity e = ecs_clone(world, 0, prefab, 1);

static inline entity zox_ins(ecs* world, entity prefab) {
    return ecs_new_w_pair(world, EcsIsA, prefab);
}

// an instance of this prefab (directly)
#define zox_is_instance_of(e, prefab) ecs_has_pair(world, e, EcsIsA, prefab)

#define zox_apply_prefab(e, prefab) ecs_add_pair(world, e, EcsIsA, prefab)

static inline byte zox_has_multiple_prefab_bases(ecs* world, entity member) {
    const entity second = ecs_get_target(world, member, EcsIsA, 1);
    return second && ecs_owns_id(world, member, ecs_pair(EcsIsA, second));
}
