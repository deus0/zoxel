static int chunk_transition_update_compare(const void* a, const void* b) {
    const ChunkTransitionUpdate* left = a;
    const ChunkTransitionUpdate* right = b;
    return left->score < right->score ? -1 : left->score > right->score ? 1 : 0;
}

// Near chunks first, with one second of queue age counting as one closer distance, as the stream queue does.
//  - three steps: each terrain's queue emptied, every lod dirty chunk added to its terrain's (a query over chunks: was
//    every terrain child looked up each frame, 7000 at a load, most of a loading frame), then sorted
//  - only a group's owner queued: at a load most dirty chunks wait on a neighbour's group (900 owners of 6000 dirty)
void chunk_mesh_queue_clear_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(ChunkTransitionQueue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ChunkTransitionQueue, queue);
        queue->length = 0;
    }
    zox_sys_on_end();
} zoxd_system(chunk_mesh_queue_clear_system);

void chunk_mesh_queue_add_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChunkLodDirty);
    zox_sys_out(ChunkTransitionQueued);
    const double now = zox_current_time;
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ChunkLodDirty, dirty);
        if (dirty->value != zox_chunk_lod_dirty_toggle) {
            continue;
        }
        zox_sys_e();
        if (zox_chunks3_atomic_transitions && !chunk_transition_owns(world, e)) {
            continue;   // a neighbour's group takes it
        }
        zox_sys_o(ChunkTransitionQueued, queued);
        ChunkTransitionQueue* queue = zox_getm(zox_get_parent(world, e), ChunkTransitionQueue);
        if (!queue) {
            continue;
        }
        if (queued->value == 0) {
            queued->value = now;
        }
        const double distance = zox_has(e, RenderDistance) ? zox_getv(e, RenderDistance) : 0;
        add_to_ChunkTransitionQueue(queue, (ChunkTransitionUpdate) { e, distance + queued->value });
    }
    zox_sys_on_end();
} zoxd_system(chunk_mesh_queue_add_system);

void chunk_mesh_queue_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(ChunkTransitionQueue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ChunkTransitionQueue, queue);
        if (queue->length > 1) {
            qsort(queue->value, queue->length, sizeof(ChunkTransitionUpdate), chunk_transition_update_compare);
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk_mesh_queue_system);
