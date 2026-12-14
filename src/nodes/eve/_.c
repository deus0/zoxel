// work a process waits on (a model's wfc, a texture's step): a node's event starts it on the worked entity, linking
//  its process (ProcessLink), a system there does it and adds core End; this ends the process's node, the next begins
void process_work_end_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity process = zox_get_link(world, e, ProcessLink);
        if (!zox_valid(process)) {
            continue;
        }
        zox_unlink(world, e, ProcessLink, process);
        delayed_node_end(world, process);
    }
}

// a process waits on e's work: its system adds End when done (process_work_end_event)
//  - one it was working for already (regenerated before it was done) ends too: its work is redone for this one
void process_work_start(ecs* world, entity process, entity e) {
    const entity before = zox_get_link(world, e, ProcessLink);
    if (zox_valid(before) && before != process) {
        delayed_node_end(world, before);
    }
    zox_link(world, e, ProcessLink, process);
}

// a NodeGraphLinker's process exits: its entity free to run its graph again, at once if a Generate came meanwhile
void node_graph_exit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity target = find_node_variable(world, e, node_graph_target);
        const entity linker = target ? zox_get_link(world, target, ValueLink) : 0;
        if (!zox_valid(linker) || zox_get_link(world, linker, NodeProcessLink) != e) {
            continue;
        }
        zox_unlink(world, linker, NodeProcessLink, e);
        zox_remove(linker, Generating);
        if (zox_has(linker, NodeGraphRerun)) {
            zox_remove(linker, NodeGraphRerun);
            zox_setv(linker, Generate, zox_dirty_trigger);
        }
    }
}

// a NodeGraphLinker deleted mid run: its process too (it waited on its work forever, its variables with it)
void node_graph_linker_removed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity process = zox_get_link(world, e, NodeProcessLink);
        if (zox_valid(process)) {
            zox_delete(process);
        }
    }
}

void zox_events_nodes(ecs* world) {
    zox_observe(node_graph_linker_removed_event, EcsOnRemove, [none] nodes.NodeGraphLinker);
    zox_on_add(
        node_graph_exit_event,
        [none] nodes.NodeRun,
        [none] core.Exit,
    );
    zox_on_add(
        process_work_end_event,
        [none] core.End,
    );
}
