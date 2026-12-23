// tst: kill_experience, who dies gives its killer xp by its level, once (sys/experience.c)
//  - bare characters, each a soul (StatSoul): a level 5 one killed (PreDeath) by a living one and another by a dead one
//  - some frames on: the living one has 5 times 1 to 2 xp, not again a frame later, the dead one none
//  - the living one's game log has a line of the kill and one of its xp
//  - run: bash bsh/tst.sh kill_experience
#define zox_tst_kill_level 5
static entity zox_tst_kill_souls[2];    // the living killer's, the dead one's
static entity zox_tst_kill_log;
static int zox_tst_kill_frames = 0;
static float zox_tst_kill_first = 0;

static entity zox_tst_kill_soul(ecs* world, entity character, float level) {
    const entity soul = zox_new();
    zox_add(soul, StatSoul);
    zox_setv(soul, StatValue, level);
    zox_setv(soul, ExperienceValue, 0);
    zox_set_parent(world, soul, character);
    return soul;
}

byte zox_tst_kill_experience_ready(ecs* world) {
    if (!zox_tst_kill_souls[0]) {
        for (byte dead = 0; dead < 2; dead++) {
            const entity killer = zox_new(), victim = zox_new();
            if (dead) {
                zox_add(killer, Dead);
            }
            zox_tst_kill_souls[dead] = zox_tst_kill_soul(world, killer, 1);
            zox_tst_kill_soul(world, victim, zox_tst_kill_level);
            zox_setv(victim, Position3D, float3_zero);
            zox_setv(victim, Bounds3D, float3_one);
            zox_add(victim, Character);
            if (!dead) {
                zox_tst_kill_log = spawn_game_log(world, killer, 0);
            }
            zox_link(world, victim, AttackerLink, killer);
            zox_add(victim, PreDeath);
        }
        return 0;
    }
    zox_tst_waiting = "xp for a kill";
    const float experience = zox_getv(zox_tst_kill_souls[0], ExperienceValue);
    if (!zox_tst_kill_first) {
        zox_tst_kill_first = experience;
        return ++zox_tst_kill_frames > 60;
    }
    return ++zox_tst_kill_frames > 70;
}

void zox_tst_kill_experience_check(ecs* world) {
    const float living = zox_getv(zox_tst_kill_souls[0], ExperienceValue), dead = zox_getv(zox_tst_kill_souls[1], ExperienceValue);
    const float least = experience_gain_base + zox_tst_kill_level * experience_per_level_min;
    const float most = experience_gain_base + zox_tst_kill_level * experience_per_level_max;
    zox_tst_check(living >= least && living <= most, "the killer has [%.2f] xp, not [%.2f] to [%.2f]", living, least, most);
    zox_tst_check(living == zox_tst_kill_first, "it was given again, [%.2f] then [%.2f]", zox_tst_kill_first, living);
    zox_tst_check(!dead, "the dead killer has [%.2f] xp", dead);
    const ordered_children lines = zox_get_ordered_children(world, zox_tst_kill_log);
    int kills = 0, gains = 0;
    for (int i = 0; i < lines.length; i++) {
        kills += zox_has(lines.value[i], GameLogCombat);
        gains += zox_has(lines.value[i], GameLogLevel);
    }
    zox_tst_check(kills == 1 && gains == 1, "the killer's log has [%i] kills and [%i] xp lines, not one each", kills, gains);
}
