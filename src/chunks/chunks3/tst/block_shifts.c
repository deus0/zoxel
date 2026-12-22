// tst: block_shifts, a world saved and loaded again as its realm's blocks shift: every voxel is still its own block
//  - a realm a session in one folder, each with its blocks in another order: some added before the rest, some gone, one
//    come back. The first saves a chunk of all its blocks, the rest load it
//  - each voxel's block is found by its persistent ID (block_id_of); one whose block has gone is air, and stays air when
//    its block comes back
//  - run: bash bsh/tst.sh block_shifts
#define block_shift_blocks 12

// a session's realm of these blocks, indexed and its saved chunks remapped, as after its generation
static entity zox_tst_block_shift_realm(ecs* world, const char* folder, const char* const names[block_shift_blocks]) {
    const entity realm = zox_new();
    zox_add(realm, Realm);
    zox_set(realm, BlockLinks, { 0 });
    for (int i = 0; i < block_shift_blocks && names[i]; i++) {
        const entity e = zox_new();
        set_ZoxName(world, e, names[i]);
        zox_add(e, Block);
        zox_setv(e, BlockIndex, 0);
        zox_set_parent(world, e, realm);
    }
    set_FolderPath(world, realm, folder);
    zox_add(realm, BlocksDirty);
    zox_run(world, zox_id(realm_blocks_dirty_system));
    zox_run(world, zox_id(block_table_system));
    return realm;
}

// a new folder under the tests' with no table in it
static char* zox_tst_block_shift_folder(const char* name) {
    char* folder = join_paths(zox_tst_dir(), name);
    create_new_directory(folder);
    char* table = join_path(folder, "blocks.txt");
    remove(table);
    free(table);
    return folder;
}

static void zox_tst_block_shift_save(const char* path, const VoxelNode* node) {
    FILE* file = fopen(path, "wb");
    zox_tst_check(file != NULL, "couldn't write [%s]", path);
    if (file) {
        BlockDatas datas = zox_tst_datas_new();
        save_voxel_node(file, node);
        save_block_datas(file, &datas);
        fclose(file);
    }
}

// how many voxels of a saved chunk aren't the block they were: ids are the saved chunk's by its indexes, "" air or gone
static int zox_tst_block_shift_wrong(ecs* world, entity realm, const char* path, const VoxelNode* saved,
    char ids[block_shift_blocks + 1][block_id_max], int* air)
{
    FILE* file = fopen(path, "rb");
    if (!file) {
        return -1;
    }
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    VoxelNode loaded;
    create_VoxelNode(&loaded);
    load_voxel_node(world, file, &loaded);
    fclose(file);
    int wrong = 0;
    *air = 0;
    for (int i = 0; i < zox_tst_io_volume; i++) {
        const byte3 p = zox_tst_io_position(i);
        const byte now = getv_VoxelNode(&loaded, zox_tst_io_depth, p);
        const char* id = now && now <= blocks->length ? zox_get_name(blocks->value[now - 1]) : "";
        wrong += strcmp(id, ids[getv_VoxelNode(saved, zox_tst_io_depth, p)]) != 0;
        *air += !now;
    }
    collapse_VoxelNode(&loaded);
    return wrong;
}

void zox_tst_block_shifts_check(ecs* world) {
    const char* const sessions[][block_shift_blocks] = {
        { "dirt", "grass", "dirt", "stone", "sand", "dirt", "wood", "leaves" },
        { "dirt", "grass", "dirt", "stone", "sand", "dirt", "wood", "leaves" },                           // nothing shifts
        { "water", "snow", "dirt", "grass", "dirt", "stone", "sand", "dirt", "wood", "leaves", "dirt" },  // some added
        { "leaves", "water", "stone", "dirt", "wood", "dirt", "grass", "dirt", "snow", "dirt" },          // sand gone
        { "sand", "wood", "leaves", "grass", "dirt", "stone", "dirt" },                                   // back, a dirt gone
    };
    char* folder = zox_tst_block_shift_folder("block_shifts");
    char* path = join_path(folder, "chunk_0_0_0.dat");
    char ids[block_shift_blocks + 1][block_id_max] = { 0 };
    VoxelNode saved;
    int last_air = 0;
    for (int s = 0; s < (int) (sizeof(sessions) / sizeof(sessions[0])); s++) {
        const entity realm = zox_tst_block_shift_realm(world, folder, sessions[s]);
        const BlockLinks* blocks = zox_get(realm, BlockLinks);
        if (!s) {
            for (int i = 0; i < blocks->length; i++) {
                snprintf(ids[i + 1], block_id_max, "%s", zox_get_name(blocks->value[i]));
            }
            zox_tst_check(!strcmp(ids[1], "block_dirt") && !strcmp(ids[3], "block_dirt_2"), "the dirts aren't numbered");
            zox_tst_io_random_tree(&saved, 60000, blocks->length + 1);
            zox_tst_block_shift_save(path, &saved);
        }
        for (int i = 1; i <= block_shift_blocks; i++) {     // one gone now is gone for good
            ids[i][0] = ids[i][0] && zox_lookup_child(world, realm, ids[i]) ? ids[i][0] : 0;
        }
        int air = 0;
        const int wrong = zox_tst_block_shift_wrong(world, realm, path, &saved, ids, &air);
        zox_log("[tst] block_shifts session [%i] [%i] of [%i] voxels not their block, [%i] air", s, wrong, zox_tst_io_volume, air);
        zox_tst_check(!wrong, "session [%i] has [%i] voxels that aren't their block", s, wrong);
        zox_tst_check(!s || (s < 3 ? air == last_air : air > last_air), "session [%i] has [%i] air, [%i] before", s, air, last_air);
        last_air = air;
        zox_delete(realm);
    }
    collapse_VoxelNode(&saved);
    free(path);
    free(folder);
}

// tst: block_gone, the smallest of these: a chunk of 3 blocks saved, the middle one gone, the chunk loaded
//  - the first and last are still themselves (the last's index moved down), the gone one's voxel is air
//  - run: bash bsh/tst.sh block_gone
void zox_tst_block_gone_check(ecs* world) {
    char* folder = zox_tst_block_shift_folder("block_gone");
    char* path = join_path(folder, "chunk_0_0_0.dat");
    const char* const before[block_shift_blocks] = { "dirt", "stone", "sand" };
    const char* const after[block_shift_blocks] = { "dirt", "sand" };
    const entity first = zox_tst_block_shift_realm(world, folder, before);
    VoxelNode chunk;
    create_VoxelNode(&chunk);
    for (byte x = 0; x < 3; x++) {
        set_VoxelNode(&chunk, zox_tst_io_depth, (byte3) { x, 0, 0 }, x + 1);
    }
    zox_tst_block_shift_save(path, &chunk);
    collapse_VoxelNode(&chunk);
    zox_delete(first);
    const entity realm = zox_tst_block_shift_realm(world, folder, after);
    FILE* file = fopen(path, "rb");
    zox_tst_check(file != NULL, "the chunk isn't there");
    if (file) {
        create_VoxelNode(&chunk);
        load_voxel_node(world, file, &chunk);
        fclose(file);
        const byte expected[3] = { 1, 0, 2 };   // dirt, air, sand
        for (byte x = 0; x < 3; x++) {
            const byte now = getv_VoxelNode(&chunk, zox_tst_io_depth, (byte3) { x, 0, 0 });
            zox_tst_check(now == expected[x], "the [%s] loads as index [%i], not [%i]", before[x], now, expected[x]);
        }
        collapse_VoxelNode(&chunk);
    }
    zox_delete(realm);
    free(path);
    free(folder);
}

// tst: block_table_older, a table from before IDs (a version, then a name and seed a line) read by its names
//  - run: bash bsh/tst.sh block_table_older
void zox_tst_block_table_older_check(ecs* world) {
    char* folder = zox_tst_block_shift_folder("block_table_older");
    char* table = join_path(folder, "blocks.txt");
    char* path = join_path(folder, "chunk_0_0_0.dat");
    FILE* file = fopen(table, "w");
    zox_tst_check(file != NULL, "couldn't write [%s]", table);
    if (file) {
        fprintf(file, "keys 2\ndirt 2\nred sand 1\ngone 9\n");
        fclose(file);
    }
    VoxelNode saved;
    zox_tst_io_random_tree(&saved, 3000, 4);
    zox_tst_block_shift_save(path, &saved);
    const char* const names[block_shift_blocks] = { "red sand", "dirt", "dirt" };
    const entity realm = zox_tst_block_shift_realm(world, folder, names);
    char ids[block_shift_blocks + 1][block_id_max] = { "", "block_dirt", "block_red_sand", "" };
    int air = 0;
    const int wrong = zox_tst_block_shift_wrong(world, realm, path, &saved, ids, &air);
    zox_tst_check(!wrong, "[%i] voxels aren't the block their older table names", wrong);
    char lines[block_table_max][block_id_max];
    zox_tst_check(block_table_read(table, lines) == 3 && !strcmp(lines[2], "block_dirt_2"), "the table isn't the realm's now");
    zox_delete(realm);
    collapse_VoxelNode(&saved);
    free(table);
    free(path);
    free(folder);
}

void zox_tsts_block_shifts() {
    zox_tst_add("block_gone", zox_tst_chunk_io_ready, zox_tst_block_gone_check, 30);
    zox_tst_set_setup("block_gone", NULL, 1);
    zox_tst_add("block_shifts", zox_tst_chunk_io_ready, zox_tst_block_shifts_check, 30);
    zox_tst_set_setup("block_shifts", NULL, 1);
    zox_tst_add("block_table_older", zox_tst_chunk_io_ready, zox_tst_block_table_older_check, 30);
    zox_tst_set_setup("block_table_older", NULL, 1);
}
