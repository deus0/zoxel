#include "start.c"
#include "next.c"
#include "end.c"

void zox_systems_nodes(ecs* world) {
    zox_system(
        node_start_system,
        zoxp_update,
        [none] nodes.NodeRun,
        [none] core.PreInitialize,
    );
    zox_on_add(next_node_system, [none] nodes.NodeRun, [none] core.End);
    zox_on_add(exit_node_system, [none] nodes.NodeRun, [none] core.TriggerExit);
}
