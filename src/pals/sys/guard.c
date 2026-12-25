// A pal out fights beside its owner: who it fights is its AttackerLink, as any npc's (ai aims, moves and strikes for it)
//  - who: a foe on its owner first (fighting them, or hit by them: a hit links back), then one on another of its owner's
//    pals or on itself, the nearest of them within pal_guard_distance of its owner
//  - not one running (hurt, a coward: ai flees at npc_flee_health): that's its owner's to catch
//  - no foe left, dead, gone, or its owner off: it stops there and then and follows again
//  - a timid one (Coward) doesn't fight, it stays by its owner
//  - looked over a few times a second, each pal its own frame
#define pal_guard_frames 8

static byte pal_foe_fits(ecs* world, entity e, entity character, entity foe, float3 by) {
    return zox_valid(foe) && !zox_is_disabled(foe) && !zox_has(foe, Dead) && zox_has(foe, Position3D) && zox_has(foe, Character3) &&
        !zox_has(foe, PlayerCharacter) && !zox_has(foe, PalCaptive) && !zox_has(foe, PalReleased) && !zox_has(foe, Coward) && !combat_allies(world, e, foe) &&
        foe != character && !(zox_has(foe, Behaviour) && zox_getv(foe, Behaviour) == zox_behaviour_flee) &&
        zox_get_link(world, foe, TerrainLink) == zox_get_link(world, e, TerrainLink) &&
        float3_distance(zox_getv(foe, Position3D), by) < pal_guard_distance;
}

// a foe of someone's: in a battle with them, the nearest to the pal
static entity pal_foe_on(ecs* world, entity e, entity character, entity whose, float3 at, float3 by) {
    entity found = 0;
    float closest = FLT_MAX;
    zox_each_linked(world, AttackerLink, whose, foe) {
        if (!pal_foe_fits(world, e, character, foe, by) || !zox_has(foe, CombatState) || zox_getv(foe, CombatState) == zox_combat_peace) {
            continue;
        }
        const float distance = float3_distance(zox_getv(foe, Position3D), at);
        if (distance < closest) {
            closest = distance;
            found = foe;
        }
    }
    return found;
}

static entity pal_pick_foe(ecs* world, entity e, entity character, float3 at) {
    const float3 by = zox_getv(character, Position3D);
    entity foe = pal_foe_on(world, e, character, character, at, by);
    if (foe) {
        return foe;
    }
    const entity own = zox_get_link(world, e, AttackerLink);
    if (pal_foe_fits(world, e, character, own, by)) {
        return own;
    }
    const entity owner = zox_get_link(world, e, PalOwner);
    zox_each_linked(world, PalOwner, owner, other) {
        if (!foe && zox_has(other, PalSummoned)) {
            foe = pal_foe_on(world, e, character, other, at, by);
        }
    }
    return foe;
}

void pal_guard_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(CombatState);
    zox_sys_out(Behaviour);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(CombatState, combat);
        zox_sys_o(Behaviour, behaviour);
        if (!zox_sys_turn(e, pal_guard_frames)) {
            continue;
        }
        const entity character = pal_owner_character(world, zox_get_link(world, e, PalOwner));
        const entity foe = character && !zox_has(e, Coward) ? pal_pick_foe(world, e, character, position->value) : 0;
        if (foe) {
            if (zox_get_link(world, e, AttackerLink) != foe || combat->value == zox_combat_peace) {
                combat_on_hit(world, e, foe);
            } else {
                zox_setv(e, LastCombatTime, clock_time_of(world, e));   // while there's one it keeps at it
            }
        } else if (combat->value == zox_combat_battle || (combat->value == zox_combat_peace && zox_is_linked_any(world, e, AttackerLink))) {
            pal_leave_combat(world, e);
            behaviour->value = zox_behaviour_follow;
        }
    }
    zox_sys_on_end();
} zoxd_system(pal_guard_system);
