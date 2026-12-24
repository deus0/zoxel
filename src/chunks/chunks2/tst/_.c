static byte chunk2_test_ready(ecs* world) {
    (void) world;
    return 1;
}

static void chunk2_coordinates_check(ecs* world) {
    (void) world;
    const int coordinates[] = { INT_MIN, -65, -64, -33, -32, -1, 0, 31, 32, 33, INT_MAX };
    const int chunks[] = { INT_MIN / 32, -3, -2, -2, -1, -1, 0, 0, 1, 1, INT_MAX / 32 };
    const int local[] = { 0, 31, 0, 31, 0, 31, 0, 31, 0, 1, 31 };
    for (int i = 0; i < sizeof(coordinates) / sizeof(*coordinates); i++) {
        const int j = sizeof(coordinates) / sizeof(*coordinates) - 1 - i;
        const int2 tile = { coordinates[i], coordinates[j] };
        const int2 chunk = chunk2_world_to_chunk(tile);
        const int2 offset = chunk2_world_to_local(tile);
        zox_tst_check(int2_equals(chunk, (int2) { chunks[i], chunks[j] }) &&
            int2_equals(offset, (int2) { local[i], local[j] }) && int2_equals(tile, chunk2_local_to_world(chunk, offset)),
            "wrong chunk or local offset for [%i,%i]", tile.x, tile.y);
    }
    zox_tst_check(chunks[5] != coordinates[5] / chunk2_length, "fixture must catch truncation toward zero");
}

static void chunk2_storage_check(ecs* world) {
    const entity owner = zox_new();
    const entity parent = spawn_chunk2_parent(world, owner);
    const entity chunk = spawn_chunk2(world, parent, (int2) { -1, 0 }, NULL);
    const entity east = spawn_chunk2(world, parent, int2_zero, NULL);
    const entity north = spawn_chunk2(world, parent, (int2) { -1, 1 }, NULL);
    const entity another_parent = spawn_chunk2_parent(world, owner);
    const entity isolated = spawn_chunk2(world, another_parent, (int2) { -1, 0 }, NULL);
    zox_tst_check(zox_alive(chunk) && zox_alive(east) && zox_alive(north) && zox_alive(isolated), "chunk spawns failed");
    if (!chunk || !east || !north || !isolated) {
        zox_delete(owner);
        return;
    }
    const int2 eastward = { 1, 0 };
    const int2 westward = { -1, 0 };
    zox_tst_check(chunk2_neighbor(world, chunk, eastward) == east && chunk2_neighbor(world, east, westward) == chunk &&
        chunk2_neighbor(world, chunk, (int2) { 0, 1 }) == north &&
        !chunk2_neighbor(world, isolated, eastward) && !chunk2_neighbor(world, east, (int2) { -1, 1 }),
        "cardinal neighbors were not reciprocal, parent-scoped and distinct from diagonals");
    zox_tst_check(!spawn_chunk2(world, parent, int2_zero, NULL) && !find_chunk2(world, parent, (int2) { 1, 0 }),
        "a missing or duplicate chunk resolved incorrectly");
    zox_tst_check(chunk2_write_world_tile(world, parent, (int2) { -1, 0 }, 255) &&
        chunk2_write_world_tile(world, parent, int2_zero, 13), "writing across the world origin failed");
    zox_tst_check(chunk2_read_tile(world, chunk, (int2) { 31, 0 }) == 255 &&
        chunk2_read_tile(world, east, int2_zero) == 13 && !chunk2_read_tile(world, isolated, (int2) { 31, 0 }),
        "writes aliased another tile or another chunk");
    zox_tst_check(!chunk2_write_tile(world, chunk, (int2) { 287, 0 }, 1) &&
        !chunk2_write_tile(world, chunk, (int2) { -1, 0 }, 1) &&
        !chunk2_write_world_tile(world, parent, (int2) { 32, 0 }, 1),
        "an out-of-bounds position wrapped or created a chunk");
    zox_clone(chunk);
    zox_set_parent(world, e, another_parent);
    zox_setv(e, Chunk2Position, ((int2) { -2, 0 }));
    const TileNode* original = zox_get(chunk, TileNode);
    const TileNode* copy = zox_get(e, TileNode);
    zox_tst_check(original->ptr && copy->ptr && original->ptr != copy->ptr, "copy shared its allocated tree");
    chunk2_write_tile(world, chunk, (int2) { 31, 0 }, 0);
    chunk2_reduce_tiles(world, chunk);
    zox_tst_check(count_nodes_TileNode(zox_get(chunk, TileNode)) == 1, "erasing the only tile left a sparse branch");
    zox_delete(north);
    zox_tst_check(!chunk2_neighbor(world, chunk, (int2) { 0, 1 }) &&
        zox_get_links_count(world, chunk, Chunk2NeighborLink) == 1, "a deleted neighbor left a stale link");
    zox_delete(parent);
    zox_tst_check(!zox_alive(chunk) && !zox_alive(east) && !zox_alive(north) && zox_alive(isolated) &&
        chunk2_read_tile(world, e, (int2) { 31, 0 }) == 255, "parent deletion leaked children or destroyed a copied tile");
    zox_delete(owner);
    zox_tst_check(!zox_alive(e) && !zox_alive(another_parent), "owner deletion left the copied tree's entities");
}

// tst: chunk2_places, place bounds (fun/_.c) accept the places a 32 long chunk holds and refuse the rest
//  - chunk2_local_valid takes 0 to 31 on each axis and refuses 32 and -1 offsets on either axis
//  - chunk2_position_valid takes positions whose block index fits an int and refuses INT_MAX and INT_MIN axes
static void zox_tst_chunk2_places_check(ecs* world) {
    (void) world;
    zox_tst_check(chunk2_local_valid((int2) { 0, 0 }) && chunk2_local_valid((int2) { 31, 31 }),
        "a local offset inside the chunk was refused");
    zox_tst_check(!chunk2_local_valid((int2) { 32, 0 }) && !chunk2_local_valid((int2) { 0, 32 }),
        "a local offset at 32 was accepted");
    zox_tst_check(!chunk2_local_valid((int2) { -1, 0 }) && !chunk2_local_valid((int2) { 0, -1 }),
        "a negative local offset was accepted");
    zox_tst_check(chunk2_position_valid((int2) { 0, 0 }) && chunk2_position_valid((int2) { -5, 7 }),
        "an ordinary position was refused");
    zox_tst_check(!chunk2_position_valid((int2) { INT_MAX, 0 }) && !chunk2_position_valid((int2) { 0, INT_MIN }),
        "an extreme position whose block index overflows an int was accepted");
}

static void zox_tsts_chunks2(void) {
    zox_tst_add("chunk2_coordinates", chunk2_test_ready, chunk2_coordinates_check, 15);
    zox_tst_add("chunk2_storage", chunk2_test_ready, chunk2_storage_check, 15);
    zox_tst_add("chunk2_places", chunk2_test_ready, zox_tst_chunk2_places_check, 15);
}
