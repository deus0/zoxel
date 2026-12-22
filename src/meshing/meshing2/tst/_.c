static byte tile_mesh2_ready(ecs* world) {
    (void) world;
    return 1;
}

static void tile_mesh2_check(ecs* world) {
    (void) world;
    float2 origins[] = { { -1, -1 }, { 0, 0 }, { 0.5f, 0 } };
    const TilemapUVs atlas = { .length = 3, .value = origins };
    TileNode root;
    create_TileNode(&root);
    MeshVertices2D vertices = { 0 };
    MeshUVs uvs = { 0 };
    MeshIndicies indices = { 0 };
    build_tile_mesh2(&root, &atlas, &vertices, &uvs, &indices);
    zox_tst_check(!vertices.length && !uvs.length && !indices.length, "air emitted a mesh");

    root.value = 1;
    build_tile_mesh2(&root, &atlas, &vertices, &uvs, &indices);
    zox_tst_check(vertices.length == 4 && uvs.length == 4 && indices.length == 6,
        "a uniform chunk did not fit one quad");
    zox_tst_check(vertices.value[2].x == chunk2_length && vertices.value[2].y == chunk2_length &&
        uvs.value[0].x == 0 && uvs.value[3].x == 0, "the merged quad lost tile coordinates or atlas origin");

    set_TileNode(&root, chunk2_depth, (byte2) { 1, 0 }, 0);
    set_TileNode(&root, chunk2_depth, (byte2) { 0, 1 }, 2);
    build_tile_mesh2(&root, &atlas, &vertices, &uvs, &indices);
    int coverage[chunk2_length * chunk2_length] = { 0 };
    for (int i = 0; i < vertices.length; i += 4) {
        for (int y = vertices.value[i].y; y < vertices.value[i + 2].y; y++) {
            for (int x = vertices.value[i].x; x < vertices.value[i + 2].x; x++) {
                int* cell = coverage + x + y * chunk2_length;
                zox_tst_check(!*cell, "quadtree quads overlap at [%i,%i]", x, y);
                *cell = uvs.value[i].x == 0.5f ? 2 : 1;
            }
        }
    }
    for (int i = 0; i < chunk2_length * chunk2_length; i++) {
        const byte2 position = { i % chunk2_length, i / chunk2_length };
        zox_tst_check(coverage[i] == getv_TileNode(&root, chunk2_depth, position),
            "mesh did not match the edited tile at [%i,%i]", position.x, position.y);
    }
    byte tiles[chunk2_length * chunk2_length];
    memset(tiles, 1, sizeof(tiles));
    for (int y = 0; y < chunk2_length; y++) {
        for (int x = 0; x < chunk2_length; x++) {
            tiles[x + y * chunk2_length] += (x + y) & 1;
        }
    }
    from_array_TileNode(&root, chunk2_depth, tiles);
    const int repeats = 128;
    const double start = get_time_ms();
    for (int i = 0; i < repeats; i++) {
        build_tile_mesh2(&root, &atlas, &vertices, &uvs, &indices);
    }
    const double elapsed = (get_time_ms() - start) / repeats;
    const size_t mesh_bytes = vertices.length * sizeof(float2) + uvs.length * sizeof(float2) +
        indices.length * sizeof(int);
    zox_log("[tst] [metric] tile mesh checkerboard: %i vertices, %zu mesh bytes, %.3f ms per build",
        vertices.length, mesh_bytes, elapsed);
    collapse_TileNode(&root);
    dispose_MeshVertices2D(&vertices);
    dispose_MeshUVs(&uvs);
    dispose_MeshIndicies(&indices);
}

static void zox_tsts_meshing2(void) {
    zox_tst_add("tile_mesh2", tile_mesh2_ready, tile_mesh2_check, 15);
    zox_tst_set_setup("tile_mesh2", NULL, 1);
}
