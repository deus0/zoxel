static entity prefab_tile_mesh2;

static void spawn_prefabs_meshing2(ecs* world) {
    zox_prefab();
    zox_prefab_name("tile_mesh2");
    zox_add(e, TileMesh2);
    zox_add(e, Mesh);
    zox_setv(e, Position2, float2_zero);
    zox_setv(e, Scale1, 1);
    zox_add(e, MeshIndicies);
    zox_add(e, MeshVertices2D);
    zox_add(e, MeshUVs);
    zox_setv(e, MeshGPULink, 0);
    zox_setv(e, UvsGPULink, 0);
    zox_setv(e, MeshRenderCount, 0);
    prefab_tile_mesh2 = e;
}

static float2 tile_mesh2_position(ecs* world, entity chunk, float scale) {
    const int2 tile = chunk2_local_to_world(zox_getv(chunk, Chunk2Position), int2_zero);
    return (float2) { tile.x * scale, tile.y * scale };
}

static entity spawn_tile_mesh2(ecs* world, entity chunk, entity atlas, entity material, float scale) {
    zox_instance(prefab_tile_mesh2);
    zox_set_parent(world, e, chunk);
    zox_link(world, e, MeshTextureLink, atlas);
    zox_link(world, e, MaterialLink, material);
    zox_link(world, chunk, TileMesh2Link, e);
    zox_setv(e, Scale1, scale);
    zox_setv(e, Position2, tile_mesh2_position(world, chunk, scale));
    zox_add(e, PreInitialize);
    generate_begin(world, e, zox_id(GenerateTileMesh2));
    return e;
}

// Enable meshing on an existing or newly spawned chunk parent.
void mesh_chunk2_parent(ecs* world, entity parent, entity atlas, float tile_scale) {
    if (!atlas || !(tile_scale > 0) || !isfinite(tile_scale) || zox_has(parent, MeshChunk2Parent)) {
        return;
    }
    const entity shader = spawn_shader_request(world, "shader_tile_mesh2", "tile_mesh2.vert", "tile_mesh2.frag");
    if (!shader) {
        return;
    }
    zox_instance(prefab_material);
    zox_set_parent(world, e, parent);
    zox_set_parent(world, shader, e);
    zox_link(world, e, ShaderLink, shader);
    zox_add(e, MaterialRequest);
    zox_link(world, parent, MaterialLink, e);
    zox_link(world, parent, MeshTextureLink, atlas);
    zox_setv(parent, Scale1, tile_scale);
    zox_add(parent, MeshChunk2Parent);
}
