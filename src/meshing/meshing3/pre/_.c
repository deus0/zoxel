entity prefab_chunk_mesh;
entity prefab_chunk_mesh_textured;
entity prefab_chunk_mesh_gpu;
entity prefab_chunk_material;
entity prefab_model_icon;

void prefab_add_mesh_basic(ecs *world, entity e) {
    zox_add(e, Mesh);
    zox_add(e, MeshIndicies);
    zox_add(e, MeshRenderCount);
    zox_add(e, MeshVertices);
    zox_add(e, MeshGPULink);
}

#include "mesh.c"
#include "chunk_mesh.c"
#include "model_icon.c"

void spawn_prefabs_meshing3(ecs *world) {
    prefab_chunk_mesh = spawn_prefab_chunk_mesh(
        world,
        prefab_mesh3);
    prefab_chunk_mesh_textured = spawn_prefab_chunk_mesh_textured(
        world,
        prefab_chunk_mesh);
    prefab_chunk_mesh_gpu = spawn_prefab_chunk_mesh_gpu(world, prefab_chunk_mesh_textured);
    prefab_chunk_material = spawn_prefab_chunk_material(world);
    prefab_model_icon = spawn_prefab_model_icon(world, prefab_texture, spawn_texture_graph_model_icon(world));
    // chunks3's prefabs, meshed
    prefab_add_chunk_mesh(world, prefab_chunk);
    prefab_add_static_chunk_mesh(world, prefab_static_chunk);
    prefab_add_chunk_materials(world, prefab_chunk_textured);
    prefab_add_chunk3_parent_meshing(world, prefab_chunk3_parent);
}
