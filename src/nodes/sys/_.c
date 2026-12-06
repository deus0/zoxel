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
    zox_system(
        node_begin_system,
        zoxp_post_end,
        [in] nodes.NodeBegin,
        [none] nodes.NodeRun,
    );
    zox_system(
        next_node_system,
        zoxp_update,
        [in] nodes.NodeEnd,
        [none] nodes.NodeRun,
    );
    zox_system(
        exit_node_system,
        zoxp_destroy,
        [in] nodes.NodeExit,
        [none] nodes.NodeRun,
    );
}
