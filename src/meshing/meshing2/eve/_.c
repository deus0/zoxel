static void tile_mesh2_changed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity mesh = zox_get_link(world, e, TileMesh2Link);
        if (mesh) {
            generate_begin(world, mesh, zox_id(GenerateTileMesh2));
        }
    }
}

static void tile_mesh2_position_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity mesh = zox_get_link(world, e, TileMesh2Link);
        if (mesh) {
            const float scale = zox_getv(mesh, Scale1);
            zox_setv(mesh, Position2, tile_mesh2_position(world, e, scale));
        } else {
            const entity parent = zox_get_parent(world, e);
            if (parent && zox_has(parent, MeshChunk2Parent)) {
                spawn_tile_mesh2(world, e, zox_get_link(world, parent, MeshTextureLink),
                    zox_get_link(world, parent, MaterialLink), zox_getv(parent, Scale1));
            }
        }
    }
}

static void mesh_chunk2_parent_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity atlas = zox_get_link(world, e, MeshTextureLink);
        const entity material = zox_get_link(world, e, MaterialLink);
        const float scale = zox_getv(e, Scale1);
        iter children = zox_children(world, e);
        while (zox_children_next(children)) {
            for (int c = 0; c < children.count; c++) {
                const entity chunk = children.entities[c];
                if (zox_has(chunk, Chunk2Position) && !zox_get_link(world, chunk, TileMesh2Link)) {
                    spawn_tile_mesh2(world, chunk, atlas, material, scale);
                }
            }
        }
    }
}

static void zox_events_meshing2(ecs* world) {
    zox_observer(tile_mesh2_changed_event, EcsOnSet, [in] chunks2.TileNode, [none] chunks2.Chunk2);
    zox_observer(tile_mesh2_position_event, EcsOnSet, [in] chunks2.Chunk2Position, [none] chunks2.Chunk2);
    zox_on_add(mesh_chunk2_parent_event, [none] meshing2.MeshChunk2Parent);
}
