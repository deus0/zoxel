// the realm's zoxballs (doc/design/items.md Zoxballs), each better at holding what it hits (ZoxballPower) than the last: a
//  tier a metal of the realm's, as its coins' levels (coins.c), the basest first: named after it ("<ore> zoxball"), its
//  shell that ore's colour, its band and effects the same, lighter
//  - a realm short of ores has metals from elsewhere for the rest: a name of their own, the next rarities' colours
//  - known by their tier (/give item me zoxball, zoxball_2, zoxball_3), their names each realm's own
static const float realm_zoxball_powers[] = { 1, 1.6f, 2.4f };
#define realm_zoxballs_count (sizeof(realm_zoxball_powers) / sizeof(realm_zoxball_powers[0]))
#define zoxball_glow_light 0.3f     // its band, of the way from its metal's colour to white

static void spawn_realm_zoxball(ecs* world, entity realm, entity ore, byte rarity, byte tier, uint seed, byte depth) {
    char name[48], key[16];
    if (ore) {
        ore_thing_name(world, ore, "zoxball", name, sizeof(name));
    } else {
        char metal[32];
        generate_name(seed + tier, metal);
        snprintf(name, sizeof(name), "%s zoxball", metal);
        for (char* c = name; *c; c++) {
            *c = (char) tolower(*c);
        }
    }
    const color metal = ore ? zox_getv(ore, Color) : rarity_color(world, realm, rarity, color_white);
    const color glow = color_mix(color_white, metal, zoxball_glow_light);
    const entity e = spawn_realm_item_zoxball(world, realm, name, metal, glow, realm_zoxball_powers[tier], depth);
    snprintf(key, sizeof(key), tier ? "zoxball_%i" : "zoxball", tier + 1);
    zox_set_persistent_name(world, e, key);
    zox_add_id(e, rarity_tag(rarity));
}

void spawn_realm_zoxballs(ecs* world, entity realm, uint seed, byte depth) {
    entity ores[8];
    const byte count = realm_coin_ores(world, realm, ores, 8);
    byte missing = count < realm_zoxballs_count ? realm_zoxballs_count - count : 0;
    for (byte r = 0, i = 0, tier = 0; r < 5 && tier < realm_zoxballs_count; r++) {
        const entity ore = i < count && rarity_level(world, ores[i]) == r ? ores[i++] : 0;
        if (ore || missing) {
            missing -= !ore;
            spawn_realm_zoxball(world, realm, ore, r, tier++, seed, depth);
        }
    }
}
