#include "node.c"
#include "process.c"
#include "graph.c"

entity prefab_node;
entity prefab_process;
entity prefab_nodegraph;
void spawn_prefabs_nodes(ecs* world) {
    prefab_node = spawn_prefab_node(world);
    prefab_process = spawn_prefab_process(world);
    prefab_nodegraph = spawn_prefab_nodegraph(world);
}
