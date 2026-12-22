#include "start.c"
#include "next.c"
#include "end.c"
#include "linker.c"

void zox_systems_nodes(ecs* world) {
    zox_system(
        node_start_system,
        zoxp_update,
        [in] nodes.NodeStart,
        [none] nodes.NodeRun,
    );
    zox_system(
        node_begin_system,
        zoxp_cleanup,
        [in] nodes.NodeBegin,
        [none] nodes.NodeRun,
    );
    zox_system(
        next_node_system,
        zoxp_update,
        [in] nodes.NodeEnd,
        [none] nodes.NodeRun,
    );
    zox_system_1(
        node_graph_linker_system,
        zoxp_spawn,    // it spawns: the main thread, with the other spawns
        [none] nodes.NodeGraphLinker,
        [none] core.Generate,
    );
    zox_system(
        process_start_system,
        zoxp_remove,
        [none] nodes.ProcessStart,
    );
    zox_system(
        exit_node_system,
        zoxp_destroy,
        [in] nodes.NodeExit,
        [none] nodes.NodeRun,
    );
}
