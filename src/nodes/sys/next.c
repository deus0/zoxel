// Let Exit handlers run before exit_node_system deletes the process.
void request_node_exit(ecs* world, entity process) {
    zox_setv(process, NodeExit, 1);
    zox_add(process, TriggerExit);
}

// Advance a process after its current node ends, using its selected or first link.
void next_node(ecs* world, entity process) {
    const entity previous = zox_get_link(world, process, CurrentNodeLink);
    if (!previous) {
        return;
    }
    const entity selected = zox_get_link(world, process, NextNodeLink);
    const entity next = selected ? selected : zox_get_link(world, previous, NodeLink);
    if (selected) {
        zox_unlink(world, process, NextNodeLink, selected);
    }
    if (previous == next) {
        zox_logw("Cannot progress to same node in tree [%s]", zox_getn(process));
        return;
    }
    if (next) {
        // Exclusive, so this replaces the previous link without a separate unlink losing the new one.
        zox_link(world, process, CurrentNodeLink, next);
        zox_setv(process, NodeBegin, 1);
        zox_add(process, Dirty);
    } else {
        zox_unlink(world, process, CurrentNodeLink, previous);
        request_node_exit(world, process);
    }
}

void next_node_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NodeEnd);
    for (int i = 0; i < it->count; i++) {
        if (!zox_getv(it->entities[i], NodeEnd)) {
            continue;
        }
        zox_getm(it->entities[i], NodeEnd)->value = 0;
        next_node(world, it->entities[i]);
    }
    zox_sys_on_end();
} zoxd_system(next_node_system);

// A Nodes-owned pending state survives core event cleanup and is consumed by next_node_system.
void delayed_node_end(ecs* world, entity process) {
    zox_setv(process, NodeEnd, 1);
}
