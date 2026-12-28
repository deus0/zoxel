// an ore's colour: its rarity's in the realm's theme (rarity_color: each its own hue, rarer more vivid), a little
//  varied by its seed, so a realm's ores of a rarity are known by their colour
static inline color ore_color(ecs* world, entity realm, byte rarity, lint seed) {
    return vary_color(rarity_color(world, realm, rarity, color_white), seed, 0.35f);
}

#define ore_metals_max 6
typedef struct {
    lint seed;
    color fill;
    byte rarity;    // how good it is
    char name[32];
} ore_metal;

// ores: the realm's seed picks 3 to 6, each a rarity (common the likeliest), named by its seed (its type the BlockOre
//  tag), its colour its rarity's (ore_color), crystals of a shape of their own (motifs_ore) in the theme's stone; in the ground's stone (heights/sys/landfill.c)
//  - gives metals (up to ore_metals_max) each one's metal, returns how many: what's made of them (turret.c)
byte spawn_zoxel_block_ores(ecs* world, entity realm, lint realm_seed, ore_metal* metals) {
    uint random = (uint) (seed_of(realm_seed, "ores", 0));
    const color stone = realm_color(world, realm, (theme_pick) theme_pick_stone);
    const byte count = 3 + noise_rand(&random) % (ore_metals_max - 2);
    for (byte j = 0; j < count; j++) {
        const lint seed = seed_of(realm_seed, "ore", j);
        const uint roll = noise_rand(&random) % 100;
        const byte rarity = roll < 40 ? 0 : roll < 65 ? 1 : roll < 83 ? 2 : roll < 95 ? 3 : 4;
        const color ore = ore_color(world, realm, rarity, seed);
        char name[32];
        generate_name((uint) seed, name);
        byte glow;
        BlockMotif look = block_motif(&motifs_ore, block_motif_turn(&motifs_ore, realm_seed, j), seed, &glow);
        look.second = 15 + rarity * 12;     // more of it the rarer, and brighter
        const entity model = spawn_model_motif_colored(world, "ore", realm, seed, stone, ore, ore, look, 50 + rarity * 30);
        const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, name, ore, model, 0);
        zox_add(e, BlockOre);
        zox_add_id(e, rarity_tag(rarity));
        zox_setv(e, BlockHealth, ((float2) { 10 + rarity * 3, 16 + rarity * 4 }));
        link_hit_sound(world, e, realm, &hit_sound_stone);
        metals[j] = (ore_metal) { .seed = seed, .fill = ore, .rarity = rarity };
        snprintf(metals[j].name, sizeof(metals[j].name), "%s", name);
    }
    return count;
}
