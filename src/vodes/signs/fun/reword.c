#define sign_words_max 60       // characters, a few lines on its board

// new words for the sign at block: in its block data, after its turn, saved with its chunk, and on its board; 0 if it's gone
byte sign_reword(ecs* world, entity terrain, int3 block, const char* words) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    const entity kind = realm_voxel_block(world, zox_get_parent(world, terrain), terrain_voxel_at(world, terrain, block));
    if (!chunk || !zox_has(chunk, BlockDatas) || !zox_valid(kind) || !zox_has(kind, SignBoardSize)) {
        return 0;
    }
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    BlockDatas* datas = zox_getm(chunk, BlockDatas);
    char text[sign_words_max + 1];
    snprintf(text, sizeof(text), "%s", words);
    set_block_data_words(datas, local, get_block_data(datas, local), text);
    zox_octree_lock_end(lock);
    chunk_edited(world, chunk);
    const entity vox = terrain_vode_at(world, terrain, block);
    if (zox_valid(vox)) {
        sign_draw(world, vox);
    }
    return 1;
}
