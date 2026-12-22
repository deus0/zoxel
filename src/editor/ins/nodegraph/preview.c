// its window redrawn with its preview, but not under a menu open or opening, or a value typed: they would be gone
static void nodegraph_preview_redraw(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (!list) {
        return;
    }
    if (zox_getv(window, NodegraphRedraw) || zox_get_child_by_id(world, list, zox_id(NodegraphMenuKind)) ||
        (zox_valid(input_field_focus) && is_ui_within(world, input_field_focus, window))) {
        delay_event(world, &nodegraph_preview_redraw, window, 0.1);
        return;
    }
    nodegraph_window_refresh(world, window);
}

// redrawn with its preview once it's run (its stack done) and its icons are baked (polled while the window's open)
void nodegraph_preview_wait(ecs* world, entity window) {
    const entity preview = zox_valid(window) ? zox_get_link(world, window, NodegraphPreviewLink) : 0;
    if (!zox_valid(preview) || zox_getv(window, NodegraphPreviewPending)) {
        return;
    }
    entity_array_d* snapshots = zox_children_collect(world, preview, zox_id(NodeSnapshot));
    const byte running = texture_generating(world, preview);
    byte baked = !running;
    for (size_t i = 0; i < snapshots->size && baked; i++) {
        const entity icon = zox_get_link(world, snapshots->data[i], TextureLink);
        const TextureData* pixels = zox_valid(icon) ? zox_get(icon, TextureData) : NULL;
        baked = (pixels && pixels->length) || zox_has(snapshots->data[i], SoundData);     // a sound's wave is drawn with its node
    }
    dispose_entity_array_d(snapshots);
    if (baked) {
        nodegraph_sound_renew(world, window);
        const entity graph = zox_get_link(world, window, NodegraphPreviewGraphLink);
        const GraphStack* stack = zox_valid(graph) ? zox_get(graph, GraphStack) : NULL;
        if (stack && stack->count) {
            const entity step = stack->steps[stack->count - 1].node;
            const entity original = zox_get_link(world, step, NodePreviewOriginalLink);
            const entity last = find_node_snapshot(world, preview, original ? original : step);
            const entity icon = zox_get_link(world, last, TextureLink);
            if (icon) {
                zox_set_link(world, preview, TextureLink, icon);
            }
        }
        nodegraph_preview_redraw(world, window);
    } else {
        delay_event(world, &nodegraph_preview_wait, window, 0.1);
    }
}

enum {
    nodegraph_preview_queued = 1,
    nodegraph_preview_prepared,
    nodegraph_preview_stale
};

static void nodegraph_prepare_preview_delayed(ecs* world, entity window);

static void nodegraph_start_preview_delayed(ecs* world, entity window) {
    if (!zox_valid(window)) {
        return;
    }
    if (zox_getv(window, NodegraphPreviewPending) == nodegraph_preview_stale) {
        zox_setm(window, NodegraphPreviewPending, nodegraph_preview_queued);
        delay_event(world, &nodegraph_prepare_preview_delayed, window, 0);
        return;
    }
    const entity graph = zox_get_link(world, window, NodegraphPreviewGraphLink);
    zox_setm(window, NodegraphPreviewPending, 0);
    const entity preview = graph ? node_preview_spawn(world, graph, window, zox_getv(window, NodegraphPreviewSeed)) : 0;
    if (preview) {
        zox_set_link(world, window, NodegraphPreviewLink, preview);
        delay_event(world, &nodegraph_preview_wait, window, 0.1);
    } else {
        zox_delete_safe(graph);
        nodegraph_preview_redraw(world, window);
    }
}

static void nodegraph_prepare_preview_delayed(ecs* world, entity window) {
    if (!zox_valid(window)) {
        return;
    }
    const entity old = zox_get_link(world, window, NodegraphPreviewLink);
    if (zox_valid(old) && texture_generating(world, old)) {
        delay_event(world, &nodegraph_prepare_preview_delayed, window, 0.1);
        return;
    }
    zox_delete_safe(old);
    zox_delete_safe(zox_get_link(world, window, NodegraphPreviewGraphLink));
    zox_setm(window, NodegraphPreviewPending, nodegraph_preview_prepared);
    const entity edited = zox_getv(window, Target);
    if (zox_valid(edited) && zox_get_link(world, edited, NodeLink) &&
        (zox_has(edited, ModelGraph) || zox_has(edited, TextureGraph) || zox_has(edited, SoundGraph))) {
        const entity copy = clone_nodegraph_for_preview(world, edited, window);
        zox_add(copy, GraphStack);      // there as it's run, a frame on
        zox_set_link(world, window, NodegraphPreviewGraphLink, copy);
    }
    delay_event(world, &nodegraph_start_preview_delayed, window, 0);
}

// Debounce edits and finish the current isolated run before starting another.
void nodegraph_window_preview(ecs* world, entity window, entity graph, lint seed) {
    if (!zox_valid(window) || !zox_valid(graph) || zox_has(window, NodegraphCapture)) {
        return;
    }
    zox_setv(window, NodegraphPreviewSeed, seed);
    const byte pending = zox_getv(window, NodegraphPreviewPending);
    if (!pending) {
        zox_setm(window, NodegraphPreviewPending, nodegraph_preview_queued);
        delay_event(world, &nodegraph_prepare_preview_delayed, window, 0.1);
    } else if (pending == nodegraph_preview_prepared) {
        zox_setm(window, NodegraphPreviewPending, nodegraph_preview_stale);
    }
}

