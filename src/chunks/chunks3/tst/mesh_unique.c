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

void zox_tsts_chunks3_mesh_unique() {
    zox_tst_add("chunk_mesh_unique", zox_tst_chunk_mesh_unique_ready, zox_tst_chunk_mesh_unique_check, 10);
}
