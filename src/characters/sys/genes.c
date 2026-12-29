// a person's genes (doc/plans/genetics.md): name, what least and most of it are, the part of that people are born with, what it changes
//  - a kind narrows it (gene_narrow). Least and most are one for all people, so any two could have a child
//  - a body with any of them at its least or most walks, and stands up to a hit (the engine's tst genes_walk, --game zoxel, reads this list)
static Genes person_genes(void) {
    const Gene list[] = {
        { "height", 1.4f, 2, 1.5f, 1.85f, zox_id(HeightFloat), 0 },     // metres, its clothes too
        { "muscle", 0, 1, 0, 1, zox_id(BodyBuild), offsetof(float3, x) },
        { "fat", 0, 1, 0, 1, zox_id(BodyBuild), offsetof(float3, y) },
        { "hunch", 0, 1, 0, 0.25f, zox_id(BodyBuild), offsetof(float3, z) },
        { "arms", 0.8f, 1.2f, 0.9f, 1.1f, zox_id(ArmReach), 0 },
        { "skin shade", 0.5f, 1.5f, 0.7f, 1.15f, zox_id(SkinShade), 0 },
        // a face, in its head's blueprint's voxels (parts' Face), two of them one of its model's
        { "eye size", 1, 6, 2, 5, zox_id(Face), offsetof(Face, eye_size) },
        { "eye gap", 0, 6, 1.5f, 5, zox_id(Face), offsetof(Face, eye_gap) },
        { "eye height", 10, 20, 13, 17, zox_id(Face), offsetof(Face, eye_height) },
        { "eye colour", -180, 180, -130, 130, zox_id(Face), offsetof(Face, eye_turn) },      // its own hue is opposite skin, all the way round would be skin again
        { "nose length", 0, 8, 3, 6.5f, zox_id(Face), offsetof(Face, nose_length) },
        { "nose width", 1, 8, 2, 6, zox_id(Face), offsetof(Face, nose_width) },
        { "ears", 0, 3, 0, 3, zox_id(Face), offsetof(Face, ears) }
    };
    Genes genes = { 0 };
    initialize_Genes(&genes, sizeof(list) / sizeof(*list));
    memcpy(genes.value, list, sizeof(list));
    return genes;
}

// the face its realm's head has: what's cut for it fits (a monocle, an elder's look)
static void person_genes_plain_face(Genes* genes) {
    const Face face = head_face_plain(byte3_scale3f(byte3_single(32), player_head_scale));
    gene_narrow(genes, "eye size", face.eye_size, face.eye_size);
    gene_narrow(genes, "eye gap", face.eye_gap, face.eye_gap);
    gene_narrow(genes, "eye height", face.eye_height, face.eye_height);
    gene_narrow(genes, "nose length", 0, 0);
    gene_narrow(genes, "ears", 0, 0);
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
