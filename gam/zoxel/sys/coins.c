// the realm's coins (doc/design/items.md): one an ore's metal, named after the ore, its colour the ore's, its level
//  by its rarity (the commonest's coin the basest); one ore a rarity, so each level looks its own; up to 3, the realm's
//  ores (blocks, made before items)
#define realm_coins_max 3

// the realm's ores of different rarities, commonest first, up to max (the first ore of each rarity)
static byte realm_coin_ores(ecs* world, entity realm, entity* ores, byte max) {
    entity by_rarity[8] = { 0 };
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            const byte rarity = zox_has(e, BlockOre) ? rarity_level(world, e) : 8;
            if (rarity < 8 && !by_rarity[rarity]) {
                by_rarity[rarity] = e;
            }
        }
    }
    byte count = 0;
    for (byte r = 0; r < 8 && count < max; r++) {
        if (by_rarity[r]) {
            ores[count++] = by_rarity[r];
        }
    }
    return count;
}

// a thing of an ore's metal's name, "<ore> <thing>" (a coin, a sword), lowercase as data names are (names/fun/names.c)
static inline void ore_thing_name(ecs* world, entity ore, const char* thing, char* name, size_t size) {
    snprintf(name, size, "%s %s", zox_getv(ore, ZoxName), thing);
    for (char* c = name; *c; c++) {
        *c = (char) tolower(*c);
    }
}

// what the realm's smashable blocks (BlockSmash: crates, barrels, pots) hold: a coin or a few of its basest
static const byte smash_coin_chances[] = { 100, 50, 25 };     // in a hundred, a coin each

static void spawn_smash_drops(ecs* world, entity realm, entity coin) {
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        for (byte j = 0; zox_has(blocks->value[i], BlockSmash) && j < sizeof(smash_coin_chances); j++) {
            spawn_character_drop(world, blocks->value[i], coin, smash_coin_chances[j], 1);
        }
    }
}

void spawn_realm_coins(ecs* world, entity realm, uint seed, byte depth) {
    entity ores[8];
    const byte count = realm_coin_ores(world, realm, ores, realm_coins_max);
    for (byte i = 0; i < count; i++) {
        char name[48];
        ore_thing_name(world, ores[i], "coin", name, sizeof(name));
        const entity graph = spawn_model_nodegraph_coin(world, realm, zox_getv(ores[i], Color));
        const entity model = spawn_blueprint_models(world, realm, graph, seed + i, name, depth, 1).y;
        char key[48];
        ore_thing_key(world, ores[i], "coin", key, sizeof(key));
        const entity coin = spawn_item_coin(world, realm, name, model, depth, i + 1);
        zox_set_persistent_name(world, coin, key);
        if (!i) {
            spawn_smash_drops(world, realm, coin);
        }
    }
}

// the realm's basest coin (level 1), 0 if none
static inline entity realm_base_coin(ecs* world, entity realm) {
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Coin) && zox_getv(it.entities[i], ByteValue) == 1) {
                return it.entities[i];
            }
        }
    }
    return 0;
}
