entity prefab_chunk_base;
entity prefab_chunk;
entity prefab_chunk_invisible;
entity prefab_static_chunk;
entity prefab_chunk_textured;
entity prefab_chunk3_parent;

#include "chunk.c"
#include "chunk_base.c"
#include "chunk3_textured.c"
#include "static_chunk.c"
#include "chunk3_parent.c"

void spawn_prefabs_chunks(ecs *world) {
    prefab_chunk_base = spawn_prefab_chunk_base(world);
    prefab_chunk = spawn_prefab_chunk(world, prefab_chunk_base);
    prefab_static_chunk = spawn_prefab_static_chunk(world);
    prefab_chunk_invisible = spawn_prefab_chunk_invisible(world);
    prefab_chunk_textured = spawn_prefab_chunk_textured(
        world,
        prefab_chunk_invisible);
    prefab_chunk3_parent = spawn_prefab_chunk3_parent(world);
}
