// tst: combat_states, a character's combat state steps through battle and back to peace (combat_state_system)
//  - a bare entity triggered into battle: a frame each to entering and battle, where it stays while it fought lately
//  - its last fight moved back past exit_combat_time: a frame each to leaving and peace
static entity zox_tst_combatant;
static int zox_tst_combat_frame;
static const byte zox_tst_combat_states[] = { zox_combat_trigger_battle, zox_combat_enter_battle, zox_combat_battle,
    zox_combat_battle, zox_combat_trigger_leaving, zox_combat_leaving, zox_combat_peace };
#define zox_tst_combat_states_count (int) (sizeof(zox_tst_combat_states) / sizeof(*zox_tst_combat_states))

static byte zox_tst_combat_states_ready(ecs* world) {
    if (!zox_tst_combatant) {
        zox_tst_combatant = zox_new();
        zox_setv(zox_tst_combatant, LastCombatTime, zox_current_time);
        zox_setv(zox_tst_combatant, CombatState, zox_tst_combat_states[0]);
        return 0;
    }
    const byte state = zox_getv(zox_tst_combatant, CombatState);
    const byte expected = zox_tst_combat_states[++zox_tst_combat_frame];
    zox_tst_check(state == expected, "frame [%i], its combat state is [%i], not [%i]", zox_tst_combat_frame, state, expected);
    if (zox_tst_combat_frame == 3) {
        zox_setv(zox_tst_combatant, LastCombatTime, zox_current_time - exit_combat_time);
    }
    return zox_tst_combat_frame == zox_tst_combat_states_count - 1 || state != expected;
}

static void zox_tst_combat_states_check(ecs* world) {
    zox_tst_check(zox_getv(zox_tst_combatant, CombatState) == zox_combat_peace, "it never made peace");
}

// tst: death_cleanup, the dead are deleted death_body_time (2 minutes) after they died, their camera kept (death_clean_system)
//  - bare dead: one died death_body_time ago with a camera child (CameraLink), one just now
//  - after a frame: the old one is gone, its camera unparented and alive; the fresh one stays
static entity zox_tst_dead_old, zox_tst_dead_new, zox_tst_dead_camera;

static byte zox_tst_death_cleanup_ready(ecs* world) {
    if (zox_tst_dead_old) {
        return 1;
    }
    zox_tst_dead_camera = zox_new();
    zox_tst_dead_old = zox_new();
    zox_add(zox_tst_dead_old, Dead);
    zox_setv(zox_tst_dead_old, DiedTime, zox_current_time - death_body_time);
    zox_set_parent(world, zox_tst_dead_camera, zox_tst_dead_old);
    zox_set_link(world, zox_tst_dead_old, CameraLink, zox_tst_dead_camera);
    zox_tst_dead_new = zox_new();
    zox_add(zox_tst_dead_new, Dead);
    zox_setv(zox_tst_dead_new, DiedTime, zox_current_time - 2);
    return 0;
}

static void zox_tst_death_cleanup_check(ecs* world) {
    zox_tst_check(!zox_valid(zox_tst_dead_old), "the long dead wasn't cleaned up");
    zox_tst_check(zox_valid(zox_tst_dead_camera), "its camera was deleted with it");
    zox_tst_check(zox_valid(zox_tst_dead_camera) && !zox_get_parent(world, zox_tst_dead_camera), "its camera kept its parent");
    zox_tst_check(zox_valid(zox_tst_dead_new), "the newly dead was cleaned up early");
}

#include "death_sound.c"
#include "in_battle.c"

void zox_tsts_combat() {
    zox_tst_add("combat_states", zox_tst_combat_states_ready, zox_tst_combat_states_check, 10);
    zox_tst_set_setup("combat_states", NULL, 1);
    zox_tst_add("death_sound", zox_tst_death_sound_ready, zox_tst_death_sound_check, 10);
    zox_tst_set_setup("death_sound", NULL, 1);
    zox_tst_add("death_cleanup", zox_tst_death_cleanup_ready, zox_tst_death_cleanup_check, 10);
    zox_tst_set_setup("death_cleanup", NULL, 1);
    zox_tst_add("in_battle", zox_tst_in_battle_ready, zox_tst_in_battle_check, 10);
    zox_tst_set_setup("in_battle", NULL, 1);
}
