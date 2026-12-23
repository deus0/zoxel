// tst: zoxel_block_motifs, the game's grounds and their motifs (blocks/fun/motifs.c, families.c)
//  - no motif twice in a kind's list; a realm's blocks of a kind share one only once all are used
//  - no motif in two kinds, so a shape says soil, stone, sand, ore, snow or ice
//  - run: bash bsh/tst.sh zoxel_block_motifs
static void zox_tst_zoxel_motifs_kind(const char* name, const BlockMotifs* kind, int blocks) {
    int listed = 0;
    for (byte i = 0; i < kind->count; i++) {
        zox_tst_check(kind->motifs[i] < motif_end && !(listed & 1 << kind->motifs[i]), "[%s]'s motif [%i] is [%i], unknown or twice",
            name, i, kind->motifs[i]);
        listed |= 1 << kind->motifs[i];
    }
    int taken = 0, shared = 0;
    for (int i = 0; i < blocks; i++) {
        const int motif = 1 << block_motif_turn(kind, 1234, i);
        shared += (taken & motif) != 0;
        taken |= motif;
    }
    zox_log("[tst] [metric] zoxel_block_motifs [%s] [%i] motifs for [%i] blocks, [%i] share one", name, kind->count, blocks, shared);
    zox_tst_check(shared == int_max(0, blocks - kind->count), "[%s] has [%i] blocks sharing a motif", name, shared);
}

void zox_tst_zoxel_motifs_check(ecs* world) {
    (void) world;
    zox_tst_zoxel_motifs_kind("soil", &motifs_soil, zoxel_grounds);
    zox_tst_zoxel_motifs_kind("stone", &motifs_stone, zoxel_stones);
    zox_tst_zoxel_motifs_kind("sand", &motifs_sand, zoxel_sands);
    // a kind's shapes are its own: soil is told from stone by them
    const BlockMotifs* kinds[] = { &motifs_soil, &motifs_stone, &motifs_sand, &motifs_ore, &motifs_snow, &motifs_ice };
    int owned = 0;
    for (byte i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) for (byte j = 0; j < kinds[i]->count; j++) {
        zox_tst_check(!(owned & 1 << kinds[i]->motifs[j]), "kind [%i]'s motif [%i] is another kind's too", i, kinds[i]->motifs[j]);
        owned |= 1 << kinds[i]->motifs[j];
    }
}
