// A solid block on a motif (gen/motifs.c): its graph a motif node of its own, so its shape shows and is edited as any
//  model's. What a kind of block looks like is its game's data (BlockMotifs: gam/zoxel/blocks/fun/motifs.c)
typedef struct {
    byte motifs[motif_end], count;  // the motifs it comes in
    byte gap, dark, contrast, grain, hard;  // as BlockMotif's
    byte second;                    // percent of its features in its second colour, about; a third's half as many
    byte triads, glows;             // percent of its blocks with a third colour, with a second that glows
} BlockMotifs;

// the i'th block of a kind takes the kind's next motif, from one the seed starts at: none share one till all are used
static inline byte block_motif_turn(const BlockMotifs* kind, lint seed, uint i) {
    return kind->motifs[(seed_stream((uint) seed, 7) % kind->count + i) % kind->count];
}

// a kind's block on a motif, its size and its colours' shares its seed's
//  - glow: its second colour's, 0 none
BlockMotif block_motif(const BlockMotifs* kind, byte motif, lint seed, byte* glow) {
    uint random = seed_stream((uint) seed, 1);
    const byte size = seed_next_range(&random, 80, 131), second = seed_next_range(&random, kind->second * 3 / 4, kind->second * 5 / 4 + 1);
    const byte triad = seed_next_chance(&random, kind->triads);
    *glow = seed_next_chance(&random, kind->glows) ? 80 : 0;
    return (BlockMotif) { motif, size, kind->gap, kind->dark, kind->contrast, second, triad ? second / 2 : 0, kind->grain, kind->hard };
}

// a solid block's model, parent's (a realm), on a graph of its own, its child: deleted with it
//  - its second and third colours as given (an ore's), those its motif has a share of
entity spawn_model_motif_colored(ecs* world, const char* name, entity parent, lint seed, color fill, color second, color third,
    BlockMotif motif, byte glow)
{
    entity nodes[3];
    const entity kinds[] = { zox_id(ModelMotifNode), zox_id(ModelOutlineNode), zox_id(ModelEndNode) };
    const entity graph = block_graph(world, "block motif", kinds, 3, nodes);
    zox_setv(nodes[0], NodeMotif, motif);
    if (glow) {
        zox_setv(nodes[0], NodeGlow, glow);
    }
    const entity model = spawn_model_soil(world, name, parent, seed, fill, 0, graph);
    zox_set_parent_non_fragment(world, graph, model);
    if (motif.second) {
        zox_setv(model, SecondaryColor, second);
    }
    if (motif.third) {
        zox_setv(model, TertiaryColor, third);
    }
    return model;
}

// as above, its first colour fill, its second one the realm's nearest colour goes with, its third the second's partner:
//  both the seed's picks (ColorMatchLinks), as they are; no theme, no other colours
entity spawn_model_motif(ecs* world, const char* name, entity parent, lint seed, color fill, BlockMotif motif, byte glow) {
    const entity primary = motif.second ? find_nearest_color_entity(world, parent, fill) : 0;
    const entity second = primary ? find_color_match(world, primary, seed, 0) : 0;
    const entity third = second && motif.third ? find_color_match(world, primary, seed, second) : 0;
    motif.second = second ? motif.second : 0;
    motif.third = third ? motif.third : 0;
    return spawn_model_motif_colored(world, name, parent, seed, fill, second ? zox_getv(second, Color) : fill,
        third ? zox_getv(third, Color) : fill, motif, glow);
}
