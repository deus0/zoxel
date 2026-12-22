// why a realm's stats weren't found: none made yet (children 0), made but not stats, or one of the four missing
void log_realm_invalid_stats(ecs* world, entity realm) {
    int children = 0;
    int stats = 0;
    byte soul = 0, health = 0, states = 0;
    iter it2 = zox_children(world, realm);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity stat = it2.entities[j];
            children++;
            if (!zox_has(stat, Stat)) {
                continue;
            }
            stats++;
            soul |= zox_has(stat, StatLevel);
            health |= zox_has(stat, StatHealth);
            states += zox_has(stat, StatState) ? 1 : 0;
        }
    }
    // a generated realm without any stats: its game gives none (zeland), its characters go without
    if (!stats && !realm_generating(world, realm)) {
        return;
    }
    zox_loge("the realm [%s] has invalid stats: [%i] children, [%i] stats, soul [%i] health [%i] states [%i] "
        "(wants a soul, a health and two more states), generating [%i]", zox_get_name(realm), children, stats, soul,
        health, states, realm_generating(world, realm));
}

// The four realm definitions that determine a character's initial resources and level.
typedef struct {
    entity soul;
    entity health;
    entity energy;
    entity mana;
} RealmBaseStats;

static inline byte get_realm_base_stats(ecs* world, entity realm, RealmBaseStats* stats) {
    *stats = (RealmBaseStats) { 0 };
    iter it2 = zox_children(world, realm);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity stat = it2.entities[j];
            if (!zox_has(stat, Stat)) {
                continue;
            }
            if (!stats->soul && zox_has(stat, StatLevel)) {
                stats->soul = stat;
            }
            if (!stats->health && zox_has(stat, StatHealth)) {
                stats->health = stat;
            } else if (!stats->energy && zox_has(stat, StatState)) {
                stats->energy = stat;
            } else if (!stats->mana && zox_has(stat, StatState)) {
                stats->mana = stat;
            }
        }
    }
    return stats->soul && stats->health && stats->energy && stats->mana;
}

// does a character have a stat from this realm stat (its prefab may give it some)
static inline byte has_realm_stat(ecs* world, entity character, entity realm_stat) {
    iter it2 = zox_children(world, character);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            if (is_realm_stat_of(world, it2.entities[j], realm_stat)) {
                zox_children_end(it2);
                return 1;
            }
        }
    }
    return 0;
}

// a new npc's starting value of a stat (and its max, for states), npcs start full
static inline float npc_stat_start(ecs* world, const RealmBaseStats* stats, entity stat, float soul, float* max) {
    *max = 0;
    if (stat == stats->soul) {
        return soul;
    } else if (stat == stats->health) {
        return *max = health_base + soul * health_level_increase;
    } else if (stat == stats->energy) {
        return *max = energy_base + soul * energy_level_increase;
    } else if (stat == stats->mana) {
        return *max = mana_base + soul * mana_level_increase;
    } else if (zox_has(stat, StatRegen)) {
        return base_regen;
    } else if (zox_has(stat, StatSpeed)) {
        return npc_speed_at(world, stat, soul);
    } else if (zox_has(stat, StatIntelligence) || zox_has(stat, StatAgility)) {
        return npc_attribute_at(soul);
    }
    return zox_getv(stat, StatValue);  // a base, i.e. physical damage, at the realm's base value
}

// Gives a character (or a character prefab) the realm's base stats it doesn't have: what every character
//  shares, a unique one's prefab can add its own extras, the player also gets attributes and currencies
//  - soul and health given (each character kind its own), the rest follow from the soul
//  - checks the stats the character has, not ones spawned in the same deferred batch (call it once)
//  - npcs start full, the player starts its energy and mana at their base (it regenerates)
void fill_character_base_stats(ecs* world, entity character, entity realm, float soul, float health, byte is_player) {
    RealmBaseStats stats;
    if (!get_realm_base_stats(world, realm, &stats)) {
        log_realm_invalid_stats(world, realm);
        return;
    }
    iter definitions = zox_children(world, realm);
    while (zox_children_next(definitions)) {
        for (int i = 0; i < definitions.count; i++) {
            const entity stat = definitions.entities[i];
            if (!zox_has(stat, Stat) ||
                !(stat == stats.soul || stat == stats.health || stat == stats.energy || stat == stats.mana ||
                  zox_has(stat, StatRegen) || zox_has(stat, StatBase) ||
                  zox_has(stat, StatIntelligence) || zox_has(stat, StatAgility))) {
                continue;
            }
            // a player's attributes are below (from 0, it spends points), its movement speed the realm's
            if (has_realm_stat(world, character, stat) || (is_player && zox_has(stat, StatAttribute))) {
                continue;
            }
            if (stat == stats.health) {
                spawn_stat_state(world, character, stat, health, health);
                continue;
            }
            float max = 0;      // the player's speed skips npc_stat_start: unset, release kept mana's max and base (4)
            const float value = is_player && zox_has(stat, StatSpeed) ? zox_getv(stat, StatValue) :
                npc_stat_start(world, &stats, stat, soul, &max);
            if (max > 0) {
                spawn_stat_state(world, character, stat, is_player ? (stat == stats.energy ? energy_base : mana_base) : value, max);
            } else if (stat == stats.soul) {
                spawn_stat_level(world, character, stat, value);
            } else {
                spawn_stat_base(world, character, stat, value);
            }
        }
    }
    if (!is_player) {
        return;
    }
    // attributes and currencies (stat points, skill points) at 0
    iter it2 = zox_children(world, realm);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity stat = it2.entities[j];
            if (!zox_has(stat, Stat) || has_realm_stat(world, character, stat)) {
                continue;
            }
            if (zox_has(stat, StatAttribute)) {
                spawn_stat_attribute(world, character, stat, 0);
            } else if (zox_has(stat, StatCurrency)) {
                spawn_stat_currency(world, character, stat, 0);
            }
        }
    }
}


// NOTE: Gives npcs any realm base stats their prefab didn't (realm generation gives character prefabs all
//  of theirs, instances copy them, so this normally adds nothing)
void character_stats_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity realm = zox_get_link(world, e, RealmLink);
        const float soul = randf_range(1, 3);
        fill_character_base_stats(world, e, realm, soul, health_base + soul * health_level_increase, 0);
    }
    zox_sys_on_end();
} zoxd_system(character_stats_system);
