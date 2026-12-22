void tile_mesh2_build_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(MeshVertices2D);
    zox_sys_out(MeshUVs);
    zox_sys_out(MeshIndicies);
    zox_sys_in(TileNode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(MeshVertices2D, vertices);
        zox_sys_o(MeshUVs, uvs);
        zox_sys_o(MeshIndicies, indices);
        const entity atlas = zox_get_link(world, e, MeshTextureLink);
        if (!atlas || zox_has(atlas, Generating)) {
            continue;
        }
        const TilemapUVs* origins = zox_get(atlas, TilemapUVs);
        if (!origins || !origins->length) {
            continue;
        }
        build_tile_mesh2(TileNode_, origins, vertices, uvs, indices);
        zox_add(e, MeshDirty);
        generate_end(world, e, zox_id(GenerateTileMesh2));
    }
    zox_sys_on_end();
} zoxd_system(tile_mesh2_build_system);
