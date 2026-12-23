// tst: home_smash, a home's smashable blocks (build_home_smash, towns/fun/home.c), pure
//  - homes of every size, facing, one and two levels, many seeds, up to 3 each: 0 to 3, each number seen, the same seed
//    the same
//  - each on its floor, in a spot empty without them, of the kinds given; its middle column from its door in, and the
//    spot beside its bed, stay clear
//  - none allowed, none made
//  - run: bash bsh/tst.sh home_smash
#define zox_tst_hs_first 20

void zox_tst_home_smash_check(ecs* world) {
    (void) world;
    const byte smash[2] = { zox_tst_hs_first, zox_tst_hs_first + 1 };
    HomeBlocks blocks = { .wall = zox_tst_hf_wall, .floor = zox_tst_hf_floor, .roof = 3, .bed = zox_tst_hf_bed,
        .filler = zox_tst_hf_filler, .door = 10, .door_filler = 11, .table = zox_tst_hf_table, .table_lamp = zox_tst_hf_lamp,
        .stairs = zox_tst_hf_stairs, .window = zox_tst_hf_window, .smash = smash, .smash_count = 2 };
    int homes = 0, counts[4] = { 0 }, over = 0, unwanted = 0, taken = 0, floating = 0, blocked = 0, unsteady = 0;
    for (byte levels = 1; levels <= 2; levels++) for (byte facing = 0; facing < 4; facing++)
    for (int hx = 2; hx <= 6; hx++) for (int hz = levels > 1 ? 4 : 2; hz <= 6; hz++) for (uint seed = 0; seed < 12; seed++) {
        const byte2 half = facing & 1 ? (byte2) { hz, hx } : (byte2) { hx, hz };
        const TownHome h = { { 100, 100 }, half, levels == 2 ? 3 : 1, 10, facing, home_height_of(levels == 2 ? 3 : 1), NULL, seed * 977 + hx };
        static Building b, again, without;
        int3 glow;
        blocks.smash_max = 0;
        build_home(&without, &h, &blocks, &glow);
        blocks.smash_max = 3;
        build_home(&b, &h, &blocks, &glow);
        build_home(&again, &h, &blocks, &glow);
        int count = 0;
        for (int x = -hx; x <= hx; x++) for (int y = 1; y < h.height; y++) for (int z = -hz; z <= hz; z++) {
            const int at = zox_tst_hf_local(&b, &h, x, y, z), before = zox_tst_hf_local(&without, &h, x, y, z);
            unsteady += at != zox_tst_hf_local(&again, &h, x, y, z);
            unwanted += before >= zox_tst_hs_first;
            if (at == before) {
                continue;
            }
            count++;
            taken += before > 0 || at < zox_tst_hs_first || at > zox_tst_hs_first + 1;
            floating += zox_tst_hf_local(&b, &h, x, y - 1, z) != zox_tst_hf_floor;
            blocked += x == 0 || (x == -hx + 2 && z == -hz + 2);
        }
        homes++;
        over += count > 3;
        counts[count > 3 ? 3 : count]++;
    }
    zox_log("[tst] [metric] home_smash homes [%i], with 0 to 3 blocks [%i %i %i %i]", homes, counts[0], counts[1], counts[2], counts[3]);
    zox_tst_check(counts[0] && counts[1] && counts[2] && counts[3] && !over, "not 0 to 3 a home, [%i] over", over);
    zox_tst_check(!unwanted, "[%i] in homes allowed none", unwanted);
    zox_tst_check(!taken, "[%i] in place of something, or another block", taken);
    zox_tst_check(!floating, "[%i] not on the floor", floating);
    zox_tst_check(!blocked, "[%i] in the way in or beside the bed", blocked);
    zox_tst_check(!unsteady, "[%i] blocks differ with the same seed", unsteady);
}
