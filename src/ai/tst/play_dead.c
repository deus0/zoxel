// tst: play_dead_aggro, hostile npcs leave a character playing dead be (sys/sight.c monster_aggro_system,
//  fun/skills.c npc_threat_position); bare entities, no terrain or bodies
//  - a monster seeing (Target, as its sight sets it) a character playing dead: at peace, a frame later and more
//  - an npc in battle with it: it's no threat (no chase, swing or flight)
//  - it stops: the monster goes into battle with it, it's a threat again
static entity zox_tst_pda_character, zox_tst_pda_monster, zox_tst_pda_hunter;
static int zox_tst_pda_frame;

static byte zox_tst_pda_threat(ecs* world) {
    float3 position;
    return npc_threat_position(world, zox_tst_pda_hunter, &position);
}

static byte zox_tst_play_dead_aggro_ready(ecs* world) {
    if (!zox_tst_pda_character) {
        const entity e = zox_tst_pda_character = zox_new();
        zox_setv(e, Position3D, ((float3) { 2, 0, 0 }));
        zox_setv(e, Rotation3D, quaternion_identity);
        zox_add(e, PlayingDead);
        const entity monster = zox_tst_pda_monster = zox_new();
        zox_add(monster, Npc);
        zox_add(monster, Monster);
        zox_setv(monster, Target, e);
        zox_setv(monster, CombatState, zox_combat_peace);
        zox_setv(monster, LastCombatTime, 0);
        zox_tst_pda_hunter = zox_new();
        zox_set_link(world, zox_tst_pda_hunter, AttackerLink, e);
        return 0;
    }
    const entity monster = zox_tst_pda_monster;
    if (++zox_tst_pda_frame == 4) {
        zox_tst_check(zox_getv(monster, CombatState) == zox_combat_peace && !zox_get_link(world, monster, AttackerLink),
            "a monster seeing it playing dead attacked it [%i]", zox_getv(monster, CombatState));
        zox_tst_check(!zox_tst_pda_threat(world), "playing dead, it's a threat");
        zox_remove(zox_tst_pda_character, PlayingDead);
    }
    return zox_tst_pda_frame >= 8;
}

static void zox_tst_play_dead_aggro_check(ecs* world) {
    const entity monster = zox_tst_pda_monster;
    zox_tst_check(zox_getv(monster, CombatState) == zox_combat_battle && zox_get_link(world, monster, AttackerLink) == zox_tst_pda_character,
        "it stopped, the monster didn't attack it [%i]", zox_getv(monster, CombatState));
    zox_tst_check(zox_tst_pda_threat(world), "it stopped, it isn't a threat");
}
