// tst: block_data_find, find_block_data (fun/block_data.c) finds an entry by its position alone
//  - an entry is its position (3 bytes), its length, then its data: 1 2 3 is at 0, 4 5 6 at 6 in one buffer
//  - a position not packed as an entry is -1, even when its bytes sit in the buffer, and a length 0 buffer is all -1
//  - run: bash bsh/tst.sh block_data_find
static void zox_tst_block_data_find_check(ecs* world) {
    (void) world;
    byte bytes[] = { 1, 2, 3, 2, 9, 9, 4, 5, 6, 1, 7 };
    BlockDatas datas = { 0 };
    datas.value = bytes;
    datas.length = 11;
    zox_tst_check(find_block_data(&datas, (byte3) { 1, 2, 3 }) == 0, "1 2 3 is at [%i], not 0",
        find_block_data(&datas, (byte3) { 1, 2, 3 }));
    zox_tst_check(find_block_data(&datas, (byte3) { 4, 5, 6 }) == 6, "4 5 6 is at [%i], not 6",
        find_block_data(&datas, (byte3) { 4, 5, 6 }));
    zox_tst_check(find_block_data(&datas, (byte3) { 1, 2, 4 }) == -1, "1 2 4 gave [%i], not -1",
        find_block_data(&datas, (byte3) { 1, 2, 4 }));
    zox_tst_check(find_block_data(&datas, (byte3) { 9, 9, 4 }) == -1, "9 9 4 gave [%i], not -1",
        find_block_data(&datas, (byte3) { 9, 9, 4 }));
    BlockDatas empty = { 0 };
    empty.length = 0;
    const int at_start = find_block_data(&empty, (byte3) { 0, 0, 0 });
    const int at_other = find_block_data(&empty, (byte3) { 1, 2, 3 });
    zox_tst_check(at_start == -1 && at_other == -1, "a length 0 buffer gave [%i] and [%i], not -1", at_start, at_other);
}

static byte zox_tst_block_data_find_ready(ecs* world) {
    (void) world;
    return 1;
}
