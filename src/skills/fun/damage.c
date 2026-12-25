// Shared skill damage, used by melee and projectiles

static const float skill_damage_npc_multiplier = 0.7f;

// Rolls a skills damage, adding the users damage stat, i.e. physical damage (boosted by strength)
float get_skill_damage(
    ecs* world,
    entity skill,
    entity user,
    float damage_min,
    float damage_max)
{
    float damage = randf_range(damage_min, damage_max);
    entity realm_damage_stat = zox_get_link(world, skill, SkillDamageStat);
    entity damage_stat = get_user_stat_from_realm(world, user, realm_damage_stat);
    if (zox_valid(damage_stat)) {
        damage += zox_getv(damage_stat, StatValue);
    }
    if (!zox_has(user, PlayerCharacter)) {
        damage *= skill_damage_npc_multiplier;
    }
    return damage;
}

// a player's log hears of its hits, dealt and taken (whole as their popups are, under 1 its tenths)
static void log_damage(ecs* world, entity user, entity hit, float damage) {
    if (zox_has(hit, Dead)) {
        return;
    }
    char amount[16], format[64];
    snprintf(amount, sizeof(amount), damage < 1 ? "%.1g" : "%.0f",
        damage < 1 ? damage : floor(damage));
    snprintf(format, sizeof(format), "You hit %%s for %s", amount);
    game_log_add_name(world, user, zox_id(GameLogCombat), format, hit);
    snprintf(format, sizeof(format), "%%s hit you for %s", amount);
    game_log_add_name(world, hit, zox_id(GameLogCombat), format, user);
}

// Damages a character, with defence, hit sound, knockback and a damage popup
//  - skill is used for the defence stat, it can be 0 (i.e. a projectile whose skill is gone)
//  - returns 0 if the character couldn't be damaged
byte damage_character(
    ecs* world,
    entity user,
    entity hit,
    entity skill,
    float damage,
    float3 knockback_normal)
{
    if (combat_allies(world, user, hit)) {
        return 0;
    }
    // targets defence, ie physical defence (boosted by endurance)
    entity realm_damage_stat = zox_valid(skill) ?
        zox_get_link(world, skill, SkillDamageStat) :
        0;
    entity realm_defence_stat = zox_valid(realm_damage_stat) ?
        zox_get_link(world, realm_damage_stat, StatDefenceLink) :
        0;
    entity defence_stat = get_user_stat_from_realm(world, hit, realm_defence_stat);
    if (zox_valid(defence_stat)) {
        damage -= zox_getv(defence_stat, StatValue);
        if (damage < 0) {
            damage = 0;
        }
    }
    entity health = zox_get_child_by_id(world, hit, zox_id(StatHealth));
    if (!zox_valid(health)) {
        zox_loge("hit user had no health");
        return 0;
    }
    change_stat_state(world, health, -damage);
    zox_add(health, Dirty);
    zox_add(health, DataDirty);
    combat_present_hit(world, hit, user, damage, knockback_normal);
    log_damage(world, user, hit, damage);
    return 1;
}

// Queues damage on a terrain block, applied by block_damage_queue_system: hit and normal where it landed (its cracks
//  start there), zero normal for nowhere in particular
void damage_terrain_block(
    ecs* world,
    entity chunk,
    byte3 position,
    float damage,
    float3 hit,
    float3 normal)
{
    if (!zox_valid(chunk) || !zox_has(chunk, BlockDamageQueue)) {
        return;
    }
    BlockDamageUpdate update = {
        .position = position,
        .damage = damage,
        .hit = hit,
        .normal = normal
    };
    BlockDamageQueue* damage_queue = zox_getm(chunk, BlockDamageQueue);
    a_BlockDamageQueue(damage_queue, update);
}
