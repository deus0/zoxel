// The blocks a biome is made of: its realm's, linked (BlockLinks), one of each family (a tag: BlockSoil, BlockStone..)
//  - its own of a tag: biome_block, biome_block_index (0 none), where its ground, trees and roads are drawn
//  - picked (biome_pick_blocks): the nearest to its climate, less so the more biomes have it, never far off (the seed
//    between those as good). What goes with it (BlockFamilyLink: a soil's grass) comes too
//  - no two biomes the same first two (a ground and a stone)
#define biome_pick_used 0.12f       // of the whole climate range, further for each biome that has it
#define biome_pick_random 0.08f     // the seed's part

// of some blocks, the first with a tag
static inline entity biome_picked(ecs* world, const BlockLinks* blocks, entity tag) {
    for (int i = 0; blocks && i < blocks->length; i++) {
        if (zox_valid(blocks->value[i]) && zox_has_id(blocks->value[i], tag)) {
            return blocks->value[i];
        }
    }
    return 0;
}

static inline entity biome_block(ecs* world, entity biome, entity tag) {
    return biome_picked(world, zox_get(biome, BlockLinks), tag);
}

static inline byte biome_block_index(ecs* world, entity biome, entity tag) {
    const entity block = biome_block(world, biome, tag);
    return block ? zox_getv(block, BlockIndex) : 0;
}

// what a realm's biomes have picked so far: how many have each block, and each one's first two
typedef struct {
    byte uses[256];
    entity firsts[zox_biomes_max], seconds[zox_biomes_max];
    byte count;
} BiomePicks;

static inline byte biome_picked_together(const BiomePicks* picks, entity first, entity second) {
    for (byte i = 0; i < picks->count; i++) {
        if (picks->firsts[i] == first && picks->seconds[i] == second) {
            return 1;
        }
    }
    return 0;
}

static inline void biome_pick_blocks(ecs* world, const BlockLinks* blocks, BiomePicks* picks, float2 climate, lint seed,
    const entity* families, byte count, BlockLinks* picked)
{
    uint state = seed_stream((uint) seed, 41);
    const float2 at = climate_unit(climate);
    entity firsts[2] = { 0 };
    for (byte f = 0; f < count; f++) {
        int best = -1;
        float best_score = FLT_MAX;
        for (int i = 0; i < blocks->length && i < 256; i++) {
            const entity block = blocks->value[i];
            if (!zox_has_id(block, families[f]) || !zox_has(block, BlockClimate)) {
                continue;
            }
            if (f == 1 && biome_picked_together(picks, firsts[0], block)) {
                continue;
            }
            const float score = biome_climate_distance(at, climate_unit(zox_getv(block, BlockClimate))) + picks->uses[i] * biome_pick_used +
                seed_next_range(&state, 0, 1000) / 1000.0f * biome_pick_random;
            if (score < best_score) {
                best_score = score;
                best = i;
            }
        }
        if (best < 0) {
            continue;
        }
        const entity block = blocks->value[best];
        picks->uses[best]++;
        if (f < 2) {
            firsts[f] = block;
        }
        add_to_BlockLinks(picked, block);
        for (int i = 0; i < blocks->length; i++) {
            if (zox_get_link(world, blocks->value[i], BlockFamilyLink) == block) {
                add_to_BlockLinks(picked, blocks->value[i]);
            }
        }
    }
    if (picks->count < zox_biomes_max) {
        picks->firsts[picks->count] = firsts[0];
        picks->seconds[picks->count++] = firsts[1];
    }
}
