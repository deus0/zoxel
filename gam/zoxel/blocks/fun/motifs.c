// The looks of a realm's grounds: which motifs each kind comes in (src/models/gen/motifs.c) and how it feels. No two kinds
//  share a motif: its shape says what it is in every realm, its colours which one
//  - soil crumbles: round and rooted, speckled, ragged edges, soft gaps
//  - stone is hard: straight, deep gaps, lit edges, hardly a speck
//  - sand flows: stripes with no gaps, a fine grain
//  - a realm's soils each take another of theirs until all are used, its stones and sands too (families.c)
static const BlockMotifs motifs_soil = { { motif_cobbles, motif_spots, motif_web, motif_scales }, 4,
    .gap = 35, .dark = 62, .contrast = 28, .grain = 30, .second = 20, .triads = 50, .glows = 5 };
static const BlockMotifs motifs_stone = { { motif_slabs, motif_columns, motif_crystals, motif_mosaic, motif_flakes, motif_weave }, 6,
    .gap = 60, .dark = 42, .contrast = 30, .grain = 3, .hard = 1, .second = 20, .triads = 50, .glows = 15 };
static const BlockMotifs motifs_sand = { { motif_ripples, motif_zigzags, motif_swirls }, 3,
    .gap = 0, .dark = 74, .contrast = 18, .grain = 14, .second = 16, .triads = 35, .glows = 3 };
// what's in stone, on top of it, frozen: an ore's crystals in plates of stone, more of them the rarer; snow in soft mounds,
//  a glint here and there; ice glassy, cracked right through
static const BlockMotifs motifs_ore = { { motif_gems, motif_cubes, motif_seams }, 3,
    .gap = 55, .dark = 34, .contrast = 14, .grain = 3, .hard = 1, .second = 20 };
static const BlockMotifs motifs_snow = { { motif_drifts }, 1, .dark = 85, .contrast = 18 };
static const BlockMotifs motifs_ice = { { motif_fractures }, 1, .dark = 70, .contrast = 18, .hard = 1 };

entity spawn_realm_model_motif(ecs* world, const char* name, entity realm, lint seed, color fill, const BlockMotifs* kind, byte motif) {
    byte glow;
    const BlockMotif look = block_motif(kind, motif, seed, &glow);
    return spawn_model_motif(world, name, realm, seed, fill, look, glow);
}
