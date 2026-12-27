// The realm's natural blocks in families, a biome takes one of each (biomes/fun/pick.c): many grounds, stones, sands and
//  trees, each its own seed, colour and the climate it suits, those spread over all a world has
//  - a ground is its soil and what grows on it, a tree its wood, leaves and itself: picked as one (BlockFamilyLink)
//  - a realm has 255 blocks at most (BlockIndex), these are about 135
#define zoxel_grounds 14
#define zoxel_stones 12
#define zoxel_sands 8
#define zoxel_woods 10
#define zoxel_snows 2
#define zoxel_roads 3
#ifdef zox_tests
#define zoxel_family(count) int_min(count, zox_tst_zoxel_family)
#else
#define zoxel_family(count) count
#endif

static void block_suits(ecs* world, entity e, lint seed, uint family, int i) {
    zox_setv(e, BlockClimate, climate_spread(seed, 50 + family, i));
}

static void block_goes_with(ecs* world, entity e, entity first) {
    zox_set_link(world, e, BlockFamilyLink, first);
}

static void spawn_zoxel_block_families(ecs* world, entity realm, lint s) {
    for (int i = 0; i < zoxel_family(zoxel_grounds); i++) {
        const lint set = seed_of(s, "ground", i);
        const entity soil = spawn_zoxel_block_dirt(world, realm, set, block_motif_turn(&motifs_soil, s, i));
        block_suits(world, soil, s, 0, i);
        block_goes_with(world, spawn_zoxel_block_soil_grass(world, realm, set), soil);
        block_goes_with(world, spawn_zoxel_block_grass(world, realm, set), soil);
        block_goes_with(world, spawn_zoxel_block_stalks(world, realm, set), soil);
    }
    for (int i = 0; i < zoxel_family(zoxel_stones); i++) {
        block_suits(world, spawn_zoxel_block_stone(world, realm, seed_of(s, "stone", i), block_motif_turn(&motifs_stone, s, i)), s, 1, i);
    }
    for (int i = 0; i < zoxel_family(zoxel_sands); i++) {
        block_suits(world, spawn_zoxel_block_sand(world, realm, seed_of(s, "sand", i), block_motif_turn(&motifs_sand, s, i)), s, 2, i);
    }
    for (int i = 0; i < zoxel_family(zoxel_woods); i++) {
        const lint set = seed_of(s, "tree", i);
        const entity wood = spawn_zoxel_block_wood(world, realm, set);
        block_suits(world, wood, s, 3, i);
        block_goes_with(world, spawn_zoxel_block_leaves(world, realm, set), wood);
        if (zoxel_tree_variants && !zox_has(realm, WorldBlockTrees)) {
            block_goes_with(world, spawn_zoxel_block_tree(world, realm, set), wood);
        }
    }
    for (int i = 0; i < zoxel_family(zoxel_snows); i++) {
        const lint set = seed_of(s, "snow", i);
        block_suits(world, spawn_zoxel_block_snow(world, realm, set), s, 4, i);
        block_suits(world, spawn_zoxel_block_ice(world, realm, set), s, 5, i);
    }
    for (int i = 0; i < zoxel_family(zoxel_roads); i++) {
        block_suits(world, spawn_zoxel_block_road(world, realm, seed_of(s, "road", i)), s, 6, i);
    }
    // one a realm, no biome's: to build with
    spawn_zoxel_block_debris(world, realm, s);
    spawn_zoxel_block_decayed(world, realm, s);
    spawn_zoxel_block_gravel(world, realm, s);
    spawn_zoxel_block_clay(world, realm, s);
    spawn_zoxel_block_sandstone(world, realm, s);
    spawn_zoxel_block_basalt(world, realm, s);
    spawn_zoxel_block_mud(world, realm, s);
    spawn_zoxel_block_red_sand(world, realm, s);
    spawn_zoxel_block_mossy_stone(world, realm, s);
    spawn_zoxel_block_limestone(world, realm, s);
    spawn_zoxel_block_peat(world, realm, s);
    spawn_zoxel_block_loam(world, realm, s);
    spawn_zoxel_block_slate(world, realm, s);
    spawn_zoxel_block_granite(world, realm, s);
}
