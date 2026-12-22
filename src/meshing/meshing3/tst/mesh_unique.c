// tst: chunk_mesh_unique, a material never has two meshes at one depth, but can build another depth
static byte zox_tst_chunk_mesh_unique_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_chunk_mesh_unique_check(ecs* world) {
    const entity chunk = zox_new();
    const entity tilemap = zox_new();
    const entity material = spawn_chunk_material(world, chunk, zox_block_material_solid, tilemap);
    const entity first = spawn_chunk_material_mesh(world, material, tilemap, zox_block_material_solid, 4, float4x4_identity, 0);
    zox_tst_check(zox_valid(first), "the first mesh didn't spawn");
    const entity repeated = spawn_chunk_material_mesh(world, material, tilemap, zox_block_material_solid, 4, float4x4_identity, 0);
    zox_tst_check(!repeated, "the same material and depth spawned a second mesh");
    entity meshes[zox_chunk_meshes_max];
    uint count = zox_get_children_by_id(world, material, meshes, zox_chunk_meshes_max, zox_id(ChunkMesh));
    zox_tst_check(count == 1, "after the repeat the material has [%u] meshes, expected 1", count);
    const entity other = spawn_chunk_material_mesh(world, material, tilemap, zox_block_material_solid, 3, float4x4_identity, 1);
    zox_tst_check(zox_valid(other) && other != first, "a different depth didn't get its own mesh");
    count = zox_get_children_by_id(world, material, meshes, zox_chunk_meshes_max, zox_id(ChunkMesh));
    zox_tst_check(count == 2, "after another depth the material has [%u] meshes, expected 2", count);
    zox_delete(chunk);
    zox_delete(tilemap);
}

static void zox_tst_chunk_mesh_priority_check(ecs* world) {
    const entity tilemap = zox_new();
    entity meshes[2];
    entity chunks[2];
    const byte distances[2] = { 8, 2 };
    for (byte i = 0; i < 2; i++) {
        chunks[i] = zox_new();
        zox_setv(chunks[i], RenderDistance, distances[i]);
        const entity material = spawn_chunk_material(world, chunks[i], zox_block_material_solid, tilemap);
        meshes[i] = spawn_chunk_mesh_textured(world, material, float4x4_identity, 4, 0, tilemap, zox_block_material_solid);
    }
    int order[2];
    chunk_render_distance_order(world, meshes, 2, order);
    zox_tst_check(order[0] == 1 && order[1] == 0, "mesh work ordered [%i %i], not nearest first", order[0], order[1]);
    zox_setv(chunks[1], RenderDistance, 9);
    chunk_render_distance_order(world, meshes, 2, order);
    zox_tst_check(order[0] == 0 && order[1] == 1, "changing the parent distance left mesh work in stale order [%i %i]",
        order[0], order[1]);
    zox_delete(chunks[0]);
    zox_delete(chunks[1]);
    zox_delete(tilemap);
}

void zox_tsts_chunks3_mesh_unique() {
    zox_tst_add("chunk_mesh_unique", zox_tst_chunk_mesh_unique_ready, zox_tst_chunk_mesh_unique_check, 10);
    zox_tst_add("chunk_mesh_priority", zox_tst_chunk_mesh_unique_ready, zox_tst_chunk_mesh_priority_check, 10);
}
