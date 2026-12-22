// Block tables: a voxel is its block's index in its realm's BlockLinks, those indices change when blocks are added or
//  reordered, so saved chunks read as other blocks. A realm saves blocks.txt, each index's persistent ID (block_id_of,
//  blocks/fun), and once its blocks are indexed (BlockTableDirty, after generation) remaps its saved chunks if any
//  index moved.
//  - a block gone from the realm loads as air
//  - a table from before IDs (a line its block's name and seed) reads as the first block of each name
//  - main thread, it reads and writes files, once a realm a game
#define block_table_max 255

// reads blocks.txt, an ID a line, line n is index n, returns how many (0 if none)
static inline int block_table_read(const char* path, char ids[block_table_max][block_id_max]) {
    FILE* file = fopen(path, "r");
    if (!file) {
        return 0;
    }
    int count = 0;
    char line[128];
    while (count < block_table_max && fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = 0;
        char* seed = strrchr(line, ' ');    // before IDs
        if (!seed) {
            snprintf(ids[count++], block_id_max, "%s", line);
        } else if (strncmp(line, "keys ", 5)) {     // its first line, a version
            *seed = 0;
            block_id_of(line, 1, ids[count++]);
        }
    }
    fclose(file);
    return count;
}

static inline void remap_VoxelNode(VoxelNode* node, const byte* remap) {
    node->value = remap[node->value];
    if (has_children_VoxelNode(node)) {
        VoxelNode* children = get_children_VoxelNode(node);
        for (int i = 0; i < 8; i++) {
            remap_VoxelNode(&children[i], remap);
        }
    }
}

// rewrites a saved chunk through the remap, 1 if it did
static inline byte block_table_remap_chunk(ecs* world, const char* path, const byte* remap) {
    FILE* in = fopen(path, "rb");
    if (!in) {
        return 0;
    }
    VoxelNode node;
    octree_create(&node, sizeof(VoxelNode), 0);
    BlockDatas datas = { 0 };
    spinlock_init(&datas.lock);
    ActiveOctree actives = { 0 };
    const byte loaded = load_voxel_node(world, in, &node) && load_chunk_sections(in, &datas, &actives);
    fclose(in);
    if (loaded) {
        remap_VoxelNode(&node, remap);
        FILE* out = fopen(path, "wb");
        if (out) {
            save_voxel_node(out, &node);
            // its block datas and what's on kept (they stay with their voxel, its index moved or not)
            save_chunk_sections(out, &datas, &actives);
            fclose(out);
        }
    }
    dispose_BlockDatas(&datas);
    collapse_ActiveOctree(&actives);
    close_VoxelNode(&node);
    return loaded;
}

void block_table_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BlockLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(BlockLinks, blocks);
        // after generation, when every block is in
        if (realm_generating(world, e) || !zox_has(e, FolderPath)) {
            continue;
        }
        zox_remove(e, BlockTableDirty);
        const FolderPath* folder = zox_get(e, FolderPath);
        if (!folder->value[0]) {
            continue;
        }
        char* path = join_path(folder->value, "blocks.txt");
        char saved[block_table_max][block_id_max];
        const int saved_count = block_table_read(path, saved);
        const int current_count = blocks->length < block_table_max ? blocks->length : block_table_max;
        // each saved index to its block's current index
        byte remap[256];
        for (int j = 0; j < 256; j++) {
            remap[j] = j;
        }
        byte changed = 0;
        for (int j = 0; j < saved_count; j++) {
            const entity block = zox_lookup_child(world, e, saved[j]);
            const byte to = zox_valid(block) && zox_has(block, BlockIndex) ? zox_getv(block, BlockIndex) : 0;
            remap[j + 1] = to;
            changed |= to != j + 1;
        }
        if (saved_count && changed) {
            FileList files = get_files((char*)folder->value, 1);
            int remapped = 0;
            for (int f = 0; f < files.count; f++) {
                if (!strncmp(files.filenames[f], "chunk_", 6)) {
                    remapped += block_table_remap_chunk(world, files.files[f], remap);
                }
            }
            free_files(&files);
            zox_log("[block_table] [%s] block indices moved, [%i] saved chunks remapped", zox_get_name(e), remapped);
        }
        FILE* file = fopen(path, "w");
        if (file) {
            for (int j = 0; j < current_count; j++) {
                fprintf(file, "%s\n", zox_get_name(blocks->value[j]));
            }
            fclose(file);
        }
        free(path);
    }
    zox_sys_on_end();
} zoxd_system(block_table_system);
