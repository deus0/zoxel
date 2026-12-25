// sides: a character with an AllyLink (a pal, its owner) fights beside who it links, others for themselves
//  - no hit, burn or battle between two of a side: every way of hurting asks here (combat_on_hit, skills' damage_character
//    and debuffs)
static inline entity combat_side(ecs* world, entity e) {
    const entity with = zox_get_link(world, e, AllyLink);
    return zox_valid(with) ? with : e;
}

static inline byte combat_allies(ecs* world, entity a, entity b) {
    return a != b && zox_valid(a) && zox_valid(b) && combat_side(world, a) == combat_side(world, b);
}
