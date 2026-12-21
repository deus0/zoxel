#include "chunk2.c"
entity prefab_chunk2;
entity prefab_chunk2_parent;

static void spawn_prefabs_chunks2(ecs* world) {
    prefab_chunk2 = spawn_prefab_chunk2(world);
    prefab_chunk2_parent = spawn_prefab_chunk2_parent(world);
}
