// a player's character with a foe fighting it gets InBattle, removed battle_over_seconds after its last one died, gave up
//  or ran, with the BattleOver event: observers play its battle music (gam/zoxel). Deleted, it isn't over, no BattleOver
//  - a foe is in battle (CombatState) with it (AttackerLink), alive and no coward: hitting a chicken is no battle
const double battle_over_seconds = 3;

static byte is_battle_foe(ecs* world, entity foe) {
    const byte combat = zox_has(foe, CombatState) ? zox_getv(foe, CombatState) : zox_combat_peace;
    return (combat == zox_combat_trigger_battle || combat == zox_combat_enter_battle || combat == zox_combat_battle) &&
        !zox_has(foe, Dead) && !zox_has(foe, Coward);
}

void in_battle_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(BattleTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(BattleTime, last);
        const double now = clock_time_of(world, e);
        const byte is_dead = zox_has(e, Dead);
        byte foes = 0;
        zox_each_linked(world, AttackerLink, e, foe) {
            foes |= !is_dead && is_battle_foe(world, foe);
        }
        const byte was = zox_has(e, InBattle);
        if (foes) {
            last->value = now;
            if (!was) {
                zox_add(e, InBattle);
            }
        } else if (was && (is_dead || now - last->value >= battle_over_seconds)) {
            zox_remove(e, InBattle);
            zox_add(e, BattleOver);
        }
    }
    zox_sys_on_end();
} zoxd_system(in_battle_system);

// BattleOver lasts until the merge its observers run at
void battle_over_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], BattleOver);
    }
}
