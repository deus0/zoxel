// a person's genes (doc/plans/genetics.md): name, what least and most of it are, the part of that people are born with, what it changes
//  - a kind narrows it (gene_narrow). Least and most are one for all people, so any two could have a child
static Genes person_genes(void) {
    const Gene list[] = {
        { "height", 1.4f, 2, 1.5f, 1.85f, zox_id(HeightFloat), 0 },     // metres, its clothes too
        { "muscle", 0, 1, 0, 1, zox_id(BodyBuild), offsetof(float3, x) },
        { "fat", 0, 1, 0, 1, zox_id(BodyBuild), offsetof(float3, y) },
        { "hunch", 0, 1, 0, 0.25f, zox_id(BodyBuild), offsetof(float3, z) },
        { "arms", 0.8f, 1.2f, 0.9f, 1.1f, zox_id(ArmReach), 0 },
        { "skin shade", 0.5f, 1.5f, 0.7f, 1.15f, zox_id(SkinShade), 0 }
    };
    Genes genes = { 0 };
    initialize_Genes(&genes, sizeof(list) / sizeof(*list));
    memcpy(genes.value, list, sizeof(list));
    return genes;
}

// a kind's genes, no longer its caller's
static void kind_genes(ecs* world, entity kind, Genes* genes) {
    zox_set_ptr(kind, Genes, *genes);
    dispose_Genes(genes);
}

// a player's: upright, and no taller than fits a doorway in any hat
static void spawn_player_genes(ecs* world) {
    Genes genes = person_genes();
    gene_narrow(&genes, "height", 1.55f, 1.75f);
    gene_narrow(&genes, "hunch", 0, 0);
    kind_genes(world, prefab_character3_player, &genes);
}
