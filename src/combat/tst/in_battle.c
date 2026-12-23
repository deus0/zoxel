// tst: in_battle, a player's character is InBattle while a foe fights it, no longer (in_battle_system)
//  - bare entities: a character, and what attacks it, a coward first, then a slime
//  - the coward is no battle; the slime is, till battle_over_seconds after it dies: then a BattleOver, once
static entity zox_tst_battler, zox_tst_battle_foe;
static int zox_tst_battle_step, zox_tst_battle_overs;

static void zox_tst_battle_over_event(iter* it) {
    zox_tst_battle_overs += it->count;
}

static byte zox_tst_in_battle_ready(ecs* world) {
    const entity e = zox_tst_battler;
    switch (zox_tst_battle_step++) {
        case 0: {
            zox_on_add(zox_tst_battle_over_event, [none] combat.BattleOver);
            const entity character = zox_tst_battler = zox_new();
            zox_setv(character, BattleTime, 0);
            const entity foe = zox_tst_battle_foe = zox_new();
            zox_add(foe, Coward);
            zox_setv(foe, LastCombatTime, zox_current_time);
            zox_setv(foe, CombatState, zox_combat_battle);
            zox_set_link(world, foe, AttackerLink, character);
            return 0;
        }
        case 3:
            zox_tst_check(!zox_has(e, InBattle), "a coward is a battle");
            zox_remove(zox_tst_battle_foe, Coward);
            return 0;
        case 6:
            zox_tst_check(zox_has(e, InBattle), "a foe fights it, it isn't InBattle");
            zox_add(zox_tst_battle_foe, Dead);
            return 0;
        case 9:
            zox_tst_check(zox_has(e, InBattle) && !zox_tst_battle_overs, "its foe just died, its battle is over at once");
            zox_setv(e, BattleTime, zox_current_time - battle_over_seconds);
            return 0;
        case 12:
            return 1;
        default:
            return 0;
    }
}

static void zox_tst_in_battle_check(ecs* world) {
    zox_tst_check(!zox_has(zox_tst_battler, InBattle), "its foe long dead, it's still InBattle");
    zox_tst_check(zox_tst_battle_overs == 1, "its battle was over [%i] times, not once", zox_tst_battle_overs);
}
