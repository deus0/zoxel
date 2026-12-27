// tst: realm_biomes, each realm's biomes are its own, made of its blocks
//  - some seeds' realms generated: 12 to 18 biomes, each with one of every family and what goes with it, all the realm's blocks
//  - no two with the same soil and stone, none with ground far from its climate, their shares of cover sane
//  - each sky another hue than its grass
//  - each biome has a voxel tree, none does in a realm of WorldBlockTrees (the last)
//  - two realms differ: how many biomes, or their climates
//  - run: bash bsh/tst.sh realm_biomes
#define zox_tst_rb_realms 4
static entity zox_tst_rb_realm[zox_tst_rb_realms] = { 0 };

byte zox_tst_realm_biomes_ready(ecs* world) {
    zox_tst_waiting = "the realms to generate";
    for (int i = 0; i < zox_tst_rb_realms; i++) {
        if (!zox_tst_rb_realm[i]) {
            zox_tst_rb_realm[i] = zox_ins(world, prefab_realm);
            zox_setv(zox_tst_rb_realm[i], Seed, 100 + i);
            if (i == zox_tst_rb_realms - 1) {
                zox_add(zox_tst_rb_realm[i], WorldBlockTrees);
            }
            realm_generate_start(world, zox_tst_rb_realm[i]);
            return 0;
        }
        if (realm_generating(world, zox_tst_rb_realm[i]) || !zox_get(zox_tst_rb_realm[i], BiomeLinks)->length) {
            return 0;
        }
    }
    return 1;
}

void zox_tst_realm_biomes_check(ecs* world) {
    const entity tags[] = { zox_id(BlockSoil), zox_id(BlockSoilGrass), zox_id(BlockGrass), zox_id(BlockFlower), zox_id(BlockStone),
        zox_id(BlockSand), zox_id(BlockWood), zox_id(BlockLeaves), zox_id(BlockSnow), zox_id(BlockIce), zox_id(BlockRoad) };
    int alike = 0;
    for (int r = 0; r < zox_tst_rb_realms; r++) {
        const entity realm = zox_tst_rb_realm[r];
        const BiomeLinks* biomes = zox_get(realm, BiomeLinks);
        int lacking = 0, others = 0, same = 0, bad_cover = 0, flat_sky = 0, grown = 0;
        float furthest = 0;
        for (int i = 0; i < biomes->length; i++) {
            const entity e = biomes->value[i];
            for (int t = 0; t < (int) (sizeof(tags) / sizeof(entity)); t++) {
                const entity block = biome_block(world, e, tags[t]);
                lacking += !block || !biome_block_index(world, e, tags[t]);
                others += block && zox_get_parent(world, block) != realm;
            }
            grown += biome_block(world, e, zox_id(BlockTree)) != 0;
            const entity soil = biome_block(world, e, zox_id(BlockSoil)), stone = biome_block(world, e, zox_id(BlockStone));
            for (int j = 0; j < i; j++) {
                same += biome_block(world, biomes->value[j], zox_id(BlockSoil)) == soil &&
                    biome_block(world, biomes->value[j], zox_id(BlockStone)) == stone;
            }
            if (soil) {
                furthest = float_max(furthest, biome_climate_distance(climate_unit(zox_getv(e, BiomeClimate)),
                    climate_unit(zox_getv(soil, BlockClimate))));
            }
            const entity grass = biome_block(world, e, zox_id(BlockSoilGrass));
            flat_sky += grass && hue_apart(color_rgb_to_color(zox_getv(e, BiomeSkyColor)), zox_getv(grass, Color)) < zoxel_sky_apart - 1;
            const float cover = zox_getv(e, DirtChance) + zox_getv(e, GrassChance) + zox_getv(e, WeedsChance) + zox_getv(e, FlowerChance);
            bad_cover += cover < 0.5f || cover > 1.001f || zox_getv(e, GrassChance) < 0;
            zox_log("[tst] realm_biomes realm [%i] [%i] %.0f degrees %.0f%% bare [%.2f] trees [%.2f] hills [%.2f]", r, i,
                zox_getv(e, BiomeClimate).x, zox_getv(e, BiomeClimate).y, zox_getv(e, DirtChance), zox_getv(e, TreeChance),
                zox_getv(e, BiomeHeightFrequency));
        }
        zox_log("[tst] realm_biomes realm [%i] biomes [%i] blocks [%i] furthest ground [%.2f]", r, biomes->length,
            zox_get(realm, BlockLinks)->length, furthest);
        zox_tst_check(biomes->length >= zoxel_biomes_min && biomes->length <= zoxel_biomes_max, "realm [%i] has [%i] biomes", r,
            biomes->length);
        zox_tst_check(zox_get(realm, BlockLinks)->length < 256, "realm [%i] has [%i] blocks", r, zox_get(realm, BlockLinks)->length);
        zox_tst_check(grown == (r == zox_tst_rb_realms - 1 ? 0 : biomes->length), "realm [%i]: [%i] biomes have a voxel tree", r, grown);
        zox_tst_check(!lacking, "realm [%i]: its biomes lack [%i] blocks", r, lacking);
        zox_tst_check(!others, "realm [%i]: [%i] blocks of its biomes aren't its own", r, others);
        zox_tst_check(!same, "realm [%i]: [%i] biomes have another's soil and stone", r, same);
        zox_tst_check(furthest < 0.5f, "realm [%i]: a ground [%.2f] of the climate range from its biome's", r, furthest);
        zox_tst_check(!flat_sky, "realm [%i]: [%i] skies are their grass's hue", r, flat_sky);
        zox_tst_check(!bad_cover, "realm [%i]: [%i] biomes' covers don't add up", r, bad_cover);
        const BiomeLinks* last = r ? zox_get(zox_tst_rb_realm[r - 1], BiomeLinks) : NULL;
        alike += last && last->length == biomes->length && zox_getv(last->value[0], BiomeClimate).x == zox_getv(biomes->value[0], BiomeClimate).x;
    }
    zox_tst_check(!alike, "[%i] realms have the last one's biomes", alike);
}
