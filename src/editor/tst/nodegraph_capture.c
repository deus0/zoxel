// The command-line viewer uses the editor module's isolated UI fixture and the normal graph window.
static NodegraphToolRun capture_run;
static entity capture_window, capture_icons[node_stack_max + 1];
static int capture_count, capture_icons_count;     // its steps, their icons and the result's (a sound's waves are its nodes')

static byte capture_resolved_edit(ecs* world, entity graph, char* edit) {
    (void) world;
    (void) graph;
    (void) edit;
    return 1;  // property edits are already in resolved.graph
}

static entity capture_texture_icon(ecs* world, entity source) {
    const entity icon = spawn_texture(world, prefab_texture, zox_getv(source, TextureSize));
    zox_set_ptr(icon, TextureData, *zox_get(source, TextureData));
    zox_add(icon, TextureDirty);
    return icon;
}

static int capture_pending_labels(ecs* world, entity list) {
    int pending = 0;
    iter children = zox_children(world, list);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            if (zox_has(child, PanGridPeriod)) {
                continue;
            }
            const entity text = zox_has(child, Text) ? child : zox_get_child_by_id(world, child, zox_id(Text));
            pending += text && (!zox_get_children_count(world, text) || !zox_tst_text_drawn(world, text));
        }
    }
    return pending;
}

static void capture_check_fit(ecs* world, entity list) {
    const int2 viewport = zox_getv(list, LayoutSize);
    const int2 scroll = { zox_getv(list, ListScrollX), -zox_getv(list, ListScrollY) };
    int clipped = 0, small_labels = 0;
    iter children = zox_children(world, list);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            if (zox_has(child, PanGridPeriod)) {
                continue;
            }
            const entity text = zox_has(child, Text) ? child : zox_get_child_by_id(world, child, zox_id(Text));
            if (text && zox_has(text, TextFitFontSize)) {
                small_labels += zox_getv(text, TextFontSize) < zox_getv(text, TextFitFontSize);
            }
            const LayoutLinePoints* line = zox_get(child, LayoutLinePoints);
            if (line) {
                const int2 a = int2_subtract(line->start, scroll);
                const int2 b = int2_subtract(line->end, scroll);
                clipped += int_max(abs(a.x), abs(b.x)) * 2 > viewport.x ||
                    int_max(abs(a.y), abs(b.y)) * 2 > viewport.y;
            }
            const LayoutPosition* position = zox_get(child, LayoutPosition);
            const LayoutSize* bounds = zox_get(child, LayoutSize);
            if (position && bounds) {
                const int2 centered = int2_subtract(position->value, scroll);
                clipped += abs(centered.x) * 2 + bounds->value.x > viewport.x ||
                    abs(centered.y) * 2 + bounds->value.y > viewport.y;
            }
        }
    }
    entity_array_d* cards = zox_children_collect(world, list, zox_id(NodegraphCard));
    int overlap = 0;
    for (size_t i = 0; i < cards->size; i++) {
        const int2 a = zox_getv(cards->data[i], LayoutPosition);
        const int2 size_a = zox_getv(cards->data[i], LayoutSize);
        for (size_t j = i + 1; j < cards->size; j++) {
            const int2 b = zox_getv(cards->data[j], LayoutPosition);
            const int2 size_b = zox_getv(cards->data[j], LayoutSize);
            overlap += abs(a.x - b.x) * 2 < size_a.x + size_b.x && abs(a.y - b.y) * 2 < size_a.y + size_b.y;
        }
    }
    dispose_entity_array_d(cards);
    zox_tst_check(!clipped, "[%i] graph elements were clipped", clipped);
    zox_tst_check(!overlap, "[%i] node card pairs overlap", overlap);
    zox_tst_check(!small_labels, "[%i] graph labels were shrunk to fit their own bounds", small_labels);
    zox_tst_check(zox_getv(list, ListZoom) >= 1.0f, "graph labels were shrunk below their original size");
}

static int capture_ui_count(ecs* world, entity parent) {
    int count = 0;
    iter children = zox_children(world, parent);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            count += 1 + capture_ui_count(world, children.entities[i]);
        }
    }
    return count;
}

static byte nodegraph_capture_ready(ecs* world) {
    static int phase, settled, visible_icons;
    static byte layout_only;
    static double opened, stable_since;
    if (phase != 4) {
        zox_tst_progress(phase);
    }
    const char* path = getenv("zox_nodegraph_capture_path");
    NodegraphToolRun* run = &capture_run;
    if (phase == 0) {
        zox_tst_waiting = "the resolved graph and generation options";
        if (!path || strlen(path) >= sizeof(zox_screenshot_request) ||
            !nodegraph_tool_read_request(run, getenv("zox_nodegraph_capture_request"))) {
            zox_tst_check(0, "invalid capture request");
            return 1;
        }
        run->graph = load_nodegraph(world, 0, run->input);
        if (!run->graph || !nodegraph_tool_edits(world, run, capture_resolved_edit,
                zox_has(run->graph, ModelGraph) ? model_tool_bind : texture_tool_bind)) {
            zox_tst_check(0, "cannot open the resolved graph or restore its asset bindings");
            return 1;
        }
        layout_only = getenv("zox_nodegraph_layout_only") != NULL;
        entity chain[node_stack_max];
        if (!layout_only && !nodegraph_tool_chain(world, run->graph, chain, &capture_count)) {
            zox_tst_check(0, "the resolved graph has no executable chain");
            return 1;
        }
        window_size_override = nodegraph_view_capture_size(world, run->graph,
            layout_only ? 0 : nodegraph_preview_room(world, run->graph, 0));
        run->snapshots = 1;
        run->output[0] = 0;
        phase++;
        return 0;
    }
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    const byte model = zox_has(run->graph, ModelGraph), sound = zox_has(run->graph, SoundGraph);
    if (phase == 1) {
        zox_tst_mouse_end();
        const entity tooltip = zox_get_child_by_id(world, canvas, zox_id(Tooltip));
        zox_delete_safe(tooltip);
        if (layout_only) {
            opened = get_time_ms();
            capture_window = spawn_nodegraph_window_mode(world, canvas, run->graph, 0, run->seed, 1);
            phase = 4;
            return 0;
        }
        zox_add(run->graph, GraphStack);
        run->target = model ? model_tool_start(world, run) : sound ? spawn_sound_preview(world, run->graph, 0, run->seed) :
            texture_tool_start(world, run);
        if (!run->target) {
            zox_tst_check(0, "graph generation could not start");
            return 1;
        }
        phase++;
    } else if (phase == 2) {
        zox_tst_waiting = "graph generation and step snapshots";
        if (zox_has(run->target, Generating)) {
            return 0;
        }
        entity snapshots[node_stack_max];
        int count;
        if (!node_snapshots_in_order(world, run->graph, run->target, snapshots, &count)) {
            zox_tst_check(0, "generation did not produce all step snapshots");
            return 1;
        }
        capture_icons_count = sound ? 0 : count + 1;
        for (int i = 0; i < capture_icons_count; i++) {
            const entity source = i == count ? run->target : snapshots[i];
            const entity icon = model ? spawn_texture_from_vox(world, source,
                byte2_single(octree_size(zox_getv(source, NodeDepth))), direction_front) :
                capture_texture_icon(world, source);
            zox_set_parent_non_fragment(world, icon, source);
            zox_set_link(world, source, TextureLink, icon);
            capture_icons[i] = icon;
        }
        phase++;
    } else if (phase == 3) {
        zox_tst_waiting = "baked content previews";
        visible_icons = sound ? capture_count : 0;
        for (int i = 0; i < capture_icons_count; i++) {
            const TextureData* data = zox_get(capture_icons[i], TextureData);
            if (!data || !data->length || texture_generating(world, capture_icons[i])) {
                return 0;
            }
            visible_icons += i < capture_count && nodegraph_snapshot_visible(data);
        }
        opened = get_time_ms();
        capture_window = spawn_nodegraph_window_preview(world, canvas, run->graph, run->target, run->seed);
        phase++;
    } else if (phase == 4) {
        zox_tst_waiting = "the fitted nodegraph and its rendered labels";
        const entity list = get_editor_window_list(world, capture_window);
        entity icons[node_stack_max];
        const int icon_count = list ? zox_get_children_by_id(world, list, icons, node_stack_max, zox_id(NodegraphStepIcon)) : 0;
        const int pending = list ? capture_pending_labels(world, list) : 0;
        const int generating = zox_count_types(Generating);
        zox_tst_progress(4.0 + (icon_count + 1.0) / (node_stack_max + 2) / (1.0 + pending + generating));
        if (!list || icon_count != visible_icons || generating || pending) {
            settled = 0;
            return 0;
        }
        if (!settled) {
            stable_since = get_time_ms();
        }
        if (++settled < 4) {
            return 0;
        }
        capture_check_fit(world, list);
        const entity grid = zox_get_child_by_id(world, list, zox_id(PanGridPeriod));
        zox_tst_check(grid && zox_getv(grid, PanGridPeriod) == 24, "the capture has no native-scale workspace grid");
        zox_log("[nodegraph_ui] %d elements, %.2f ms to settle, %.2f ms per settled frame",
            capture_ui_count(world, list), stable_since - opened, (get_time_ms() - stable_since) / 3.0);
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", path);
        phase++;
    } else {
        zox_tst_waiting = "the screenshot";
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_check(file_exists(path), "the renderer did not save the nodegraph PNG");
        return 1;
    }
    return 0;
}
