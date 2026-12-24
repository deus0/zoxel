// Models owns voxel export and drives the normal model stack.
zox_tag(NodegraphTool);
static NodegraphToolRun nodegraph_tool;
static byte* model_tool_comparison;

// Bound the atlas memory for long batches by grouping each 64 seeds into a page.
static byte nodegraph_tool_compare(NodegraphToolRun* run, const byte* rgb, int side) {
    enum { columns_max = 8, page_size = 64 };
    const int slot = run->index % page_size;
    const int remaining = run->seeds - (run->index - slot);
    const int count = remaining < page_size ? remaining : page_size;
    const int columns = count < columns_max ? count : columns_max;
    const int width = columns * side;
    const int height = ((count + columns - 1) / columns) * side;
    if (!model_tool_comparison) {
        model_tool_comparison = calloc((size_t) width * height, 3);
        if (!model_tool_comparison) return 0;
    }
    const int x = (slot % columns) * side;
    const int y = (slot / columns) * side;
    for (int row = 0; row < side; row++) {
        memcpy(model_tool_comparison + 3 * ((y + row) * width + x), rgb + 3 * row * side, 3 * side);
    }
    if (slot + 1 < count) return 1;
    char path[4250];
    const int page = run->index / page_size;
    if (page) {
        snprintf(path, sizeof(path), "%s/comparison-%i.png", run->output, page + 1);
    } else {
        snprintf(path, sizeof(path), "%s/comparison.png", run->output);
    }
    const byte saved = zox_save_png(path, model_tool_comparison, width, height);
    free(model_tool_comparison);
    model_tool_comparison = NULL;
    return saved;
}

static byte model_tool_export(ecs* world, NodegraphToolRun* run, entity model, int step, const char* base) {
    const VoxelNode* tree = zox_get(model, VoxelNode);
    const ColorRGBs* palette = zox_get(model, ColorRGBs);
    const byte depth = zox_getv(model, NodeDepth);
    const entity node = step ? zox_get_link(world, model, SnapshotOfLink) : 0;
    // The end step can defer its bounds update until the stack system returns.
    const int3 bounds = zox_getv(node && !zox_get_link(world, node, NodeLink) ? run->target : model, ChunkSize);
    char path[4250];
    if (!tree || !palette || palette->length > UINT8_MAX || get_max_value_VoxelNode(tree) > palette->length) {
        zox_loge("[nodegraph] seed %lld step %i has voxel indices outside its palette",
            (long long) (run->seed + run->index), step);
        return 0;
    }
    snprintf(path, sizeof(path), "%s.zvox", base);
    FILE* out = fopen(path, "wb");
    if (!out) return 0;
    const byte header[] = { 'Z', 'V', 'O', 'X', 1, depth, bounds.x, bounds.y, bounds.z, palette->length };
    const byte written = fwrite(header, 1, sizeof(header), out) == sizeof(header) &&
        fwrite(palette->value, sizeof(color_rgb), palette->length, out) == (size_t) palette->length &&
        !save_voxel_node(out, tree);
    const int closed = fclose(out);
    if (!written || closed) {
        return 0;
    }

    snprintf(path, sizeof(path), "%s.vox", base);
    if (!write_vox(path, tree, palette, depth, (int3) { int_max(1, bounds.x), int_max(1, bounds.y), int_max(1, bounds.z) })) {
        return 0;
    }

    const int side = octree_size(depth);
    const int2 size = { side, side };
    color* pixels = calloc(side * side, sizeof(color));
    byte* rgb = malloc((size_t) side * side * 3);
    const byte directions[] = { direction_front, direction_right, direction_up };
    const char* names[] = { "", "-right", "-top" };
    byte saved = pixels && rgb;
    for (int view = 0; view < (run->views ? 3 : 1) && saved; view++) {
        generate_vox_texture(pixels, size, tree, palette->value, directions[view], depth, int2_zero,
            size, (color) { 32, 32, 32, 255 }, NULL, 0);
        for (int i = 0; i < side * side; i++) {
            rgb[3 * i] = pixels[i].r;
            rgb[3 * i + 1] = pixels[i].g;
            rgb[3 * i + 2] = pixels[i].b;
        }
        snprintf(path, sizeof(path), "%s%s.png", base, names[view]);
        saved = zox_save_png(path, rgb, side, side);
        if (saved && !step && !view && !run->frame && run->seeds > 1) {
            saved = nodegraph_tool_compare(run, rgb, side);
        }
    }
    free(rgb);
    free(pixels);
    return saved;
}

static byte model_tool_collect(ecs* world, NodegraphToolRun* run) {
    const lint seed = run->seed + run->index;
    const double elapsed = get_time_ms() - run->began;
    if (!nodegraph_tool_export_results(world, run, model_tool_export)) {
        return 0;
    }
    const ModelRunReport* report = zox_get(run->target, ModelRunReport);
    if (report->stage_export_failed) return 0;
    if (report->failures) run->failed = 1;
    return fprintf(run->metrics, "{\"seed\":%lld,\"depth\":%i,\"frame\":%i,\"generation_ms\":%.3f,"
        "\"wfc_attempts\":%u,\"wfc_fallbacks\":%u,\"wfc_failures\":%u,\"peak_wave_bytes\":%zu,\"wfc_ms\":%.3f,"
        "\"feature_sites\":%u,\"feature_matches\":%u,\"feature_on_site\":%u,"
        "\"solid_voxels\":%u,\"largest_piece_voxels\":%u,\"occupancy_hash\":\"%016llx\","
        "\"hierarchy_solved\":%u,\"hierarchy_skipped\":%u,\"structure_overlap\":%u,\"structure_union\":%u}\n",
        (long long) seed, run->depth, run->frame, elapsed, report->attempts, report->fallbacks, report->failures,
        report->peak_wave_bytes, report->wfc_ms, report->feature_sites, report->feature_matches, report->feature_on_site,
        report->solid, report->largest_piece, (unsigned long long) report->occupancy_hash,
        report->hierarchy_solved, report->hierarchy_skipped, report->structure_overlap, report->structure_union) > 0;
}

static int nodegraph_tool_kinds(entity* kinds) {
    const entity supported[] = {
        zox_id(ModelFillNode), zox_id(ModelBoxNode), zox_id(ModelHollowNode), zox_id(ModelFillShapeNode),
        zox_id(ModelPaintNode), zox_id(ModelSprinkleNode), zox_id(ModelSpeckleNode), zox_id(ModelColorsNode),
        zox_id(ModelSizeNode), zox_id(ModelShapeNode), zox_id(ModelMutateNode), zox_id(ModelTracesNode),
        zox_id(ModelLedsNode), zox_id(ModelRuneNode), zox_id(ModelEndNode), zox_id(ModelWfcNode), zox_id(ModelWfc2Node),
        zox_id(ModelShadesNode), zox_id(ModelRampNode), zox_id(ModelVoronoiNode), zox_id(ModelNoiseNode),
        zox_id(ModelErodeNode), zox_id(ModelFieldNode), zox_id(ModelLayerNode), zox_id(ModelBorderNode),
        zox_id(ModelTuftsNode), zox_id(ModelStrataNode), zox_id(ModelPebblesNode), zox_id(ModelRootsNode),
        zox_id(ModelSunNode), zox_id(ModelGrainNode), zox_id(ModelVeinsNode), zox_id(ModelOutlineNode),
        zox_id(ModelTintNode), zox_id(ModelSwatchNode), zox_id(ModelBlockBoxNode), zox_id(ModelRubbleNode),
        zox_id(ModelGrowthRingsNode), zox_id(ModelBarkNode), zox_id(ModelFallNode), zox_id(ModelDarkNode),
        zox_id(ModelCellsNode), zox_id(ModelMotifNode), zox_id(ModelRingsNode), zox_id(ModelBandNode), zox_id(ModelHueNode), zox_id(ModelStemsNode),
        zox_id(ModelSurfaceNode), zox_id(ModelStripesNode),
    };
    memcpy(kinds, supported, sizeof(supported));
    return sizeof(supported) / sizeof(*supported);
}

static byte nodegraph_tool_validate(ecs* world, entity graph) {
    entity kinds[64], visited[node_stack_max];
    const int kinds_count = nodegraph_tool_kinds(kinds);
    int count;
    if (!nodegraph_tool_chain(world, graph, visited, &count)) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        const entity node = visited[i];
        int matches = 0;
        for (int i = 0; i < kinds_count; i++) matches += zox_has_id(node, kinds[i]);
        if (matches != 1) {
            zox_loge("[nodegraph] unsupported or ambiguous node kind at step %i", i + 1);
            return 0;
        }
    }
    zox_add(graph, GraphStack);
    const GraphStack* stack = graph_stack(world, graph);
    for (int i = 0; i < stack->count; i++) {
        const StackStep* step = &stack->steps[i];
        const byte two = zox_has(step->node, ModelWfc2Node);
        const StackRun check = { world, step, NULL, 0 };
        const byte wfc = two || zox_has(step->node, ModelWfcNode);
        if (wfc || model_fill_node(world, step->node)) {
            const entity shape_roles[] = { zox_id(PinShape), zox_id(PinCutout), zox_id(PinWfcContain), zox_id(PinWfcFill) };
            for (int j = 0; j < (wfc ? 4 : 2); j++) {
                const entity shape = stack_input_link(&check, shape_roles[j]);
                if (shape && (!zox_valid(shape) || !zox_has(shape, Shape3))) {
                    zox_loge("[nodegraph] step %i requires a shape graph on %s", i + 1, zox_get_name(shape_roles[j]));
                    return 0;
                }
            }
        }
        if (zox_has(step->node, ModelShapeNode)) {
            const entity roles[] = { zox_id(PinPosition), zox_id(PinSize) };
            for (int j = 0; j < 2; j++) {
                const entity source = stack_input_source(&check, roles[j]);
                if (source && !zox_has(source, Byte3Value)) {
                    zox_loge("[nodegraph] step %i expects a byte3 on %s", i + 1, zox_get_name(roles[j]));
                    return 0;
                }
            }
        }
        if (!wfc) continue;
        const entity roles[] = { zox_id(PinSource), zox_id(PinDetail) };
        for (int role = 0; role < (two ? 2 : 1); role++) {
            const entity asset = stack_input_link(&check, roles[role]);
            if (!zox_valid(asset) || !zox_has(asset, VoxelNode)) {
                zox_loge("[nodegraph] step %i requires a voxel model on %s. Supply --bind NAME=FILE",
                    i + 1, zox_get_name(roles[role]));
                return 0;
            }
        }
        if (two) {
            const entity mode_source = stack_input_source(&check, zox_id(PinWfcMode));
            const ByteValue* mode = mode_source ? zox_get(mode_source, ByteValue) : NULL;
            if (mode_source && (!mode || (mode->value != wfc2_blend && mode->value != wfc2_shaped))) {
                zox_loge("[nodegraph] step %i has an invalid WFC2 mode. Expected Blend or Shaped", i + 1);
                return 0;
            }
        }
    }
    return 1;
}

static byte nodegraph_tool_schema(ecs* world, const NodegraphToolRun* run) {
    char path[4200];
    snprintf(path, sizeof(path), "%s/schema.json", run->output);
    FILE* file = fopen(path, "w");
    if (!file) return 0;
    NodegraphProperty properties[nodegraph_tool_property_max];
    const int count = nodegraph_tool_properties(properties);
    fputs("{\"properties\":[", file);
    for (int i = 0; i < count; i++) {
        fprintf(file, "%s{\"name\":\"%s\",\"type\":\"%s\"", i ? "," : "",
            properties[i].name, nodegraph_property_kinds[properties[i].type].name);
        if (properties[i].type == tool_byte) {
            const byte2 range = nodegraph_tool_byte_range(properties[i].component);
            fprintf(file, ",\"min\":%u,\"max\":%u", range.x, range.y);
        }
        fputc('}', file);
    }
    fputs("],\"nodes\":[", file);
    entity kinds[64];
    const int kinds_count = nodegraph_tool_kinds(kinds);
    for (int i = 0; i < kinds_count; i++) {
        fprintf(file, "%s\"%s\"", i ? "," : "", zox_get_name(kinds[i]));
    }
    fputs("],\"pins\":{"
        "\"PinSource\":\"voxel\",\"PinDetail\":\"voxel\",\"PinWfcMode\":\"byte\","
        "\"PinShape\":\"shape\",\"PinCutout\":\"shape\",\"PinWfcContain\":\"shape\","
        "\"PinWfcFill\":\"shape\",\"PinPosition\":\"byte3\",\"PinSize\":\"byte3\"}}\n", file);
    return fclose(file) == 0;
}

static entity nodegraph_tool_open(ecs* world, const char* input, byte depth) {
    if (!strcmp(input, "template:coin")) {
        return spawn_model_nodegraph_coin(world, 0, (color) { 230, 189, 96, 255 });
    }
    if (!strcmp(input, "template:wfc")) {
        const entity source = zox_new();
        zox_setv(source, ChunkSize, int3_single(octree_size(depth)));
        const entity graph = spawn_model_nodegraph_wfc(world, 0, source, 0, float3_one, float3_one, float3_zero);
        zox_delete(source);
        return graph;
    }
    if (!strcmp(input, "template:wfc2")) {
        const entity graph = spawn_model_nodegraph_wfc2(world, 0, "wfc2", 0, 0, wfc2_shaped,
            wfc_rule_target_volume | wfc_rule_features | wfc_rule_air_border | wfc_rule_one_piece,
            byte3_zero, byte3_zero);
        const entity guide = spawn_node_variable(world, graph, "guide");
        wire_node_input(world, zox_get_link(world, graph, NodeLink), zox_id(PinShape), guide);
        return graph;
    }
    if (!strcmp(input, "template:gravity-cube")) {
        return spawn_model_nodegraph_gravity_cube(world, 0);
    }
    if (!strcmp(input, "template:shape-box")) {
        return spawn_shape3_box(world, byte3_zero, byte3_single(octree_size(depth)));
    }
    return load_nodegraph(world, 0, input);
}

static byte model_tool_ready(ecs* world, entity model) {
    return !zox_has(model, Generating);
}

entity model_tool_start(ecs* world, NodegraphToolRun* run) {
    const entity model = zox_ins(world, prefab_vox_data);
    zox_set(model, ModelRunReport, { .stage_folder = run->snapshots && run->output[0] ? run->output : NULL });
    zox_setv(model, NodeDepth, run->depth);
    zox_setv(model, ChunkSize, int3_single(octree_size(run->depth)));
    zox_setv(model, Seed, run->seed + run->index);
    zox_setv(model, ModelFrame, run->frame);
    initialize_voxel_lock(world, model);
    if (run->snapshots) {
        zox_add(model, StackSnapshots);
    }
    model_graph_run(world, run->graph, model);
    return model;
}

void nodegraph_tool_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    NodegraphToolRun* run = &nodegraph_tool;
    if (!run->graph) {
        if (!strcmp(run->input, "-")) {
            nodegraph_tool_finish(run, nodegraph_tool_schema(world, run) ? NULL : "cannot export schema");
            goto end;
        }
        run->graph = nodegraph_tool_open(world, run->input, run->depth);
        if (!strcmp(run->input, "template:shape-box")) {
            char path[4200];
            snprintf(path, sizeof(path), "%s/resolved.graph", run->output);
            nodegraph_tool_finish(run, save_nodegraph(world, run->graph, path) ? NULL : "cannot save shape graph");
            goto end;
        }
        if (!zox_valid(run->graph) || !zox_has(run->graph, ModelGraph) ||
            !zox_get_link(world, run->graph, NodeLink)) {
            nodegraph_tool_finish(run, "expected a model graph with a start node");
            goto end;
        }
        if (!nodegraph_tool_edits(world, run, nodegraph_tool_set, model_tool_bind)) {
            nodegraph_tool_finish(run, "could not apply requested graph edits");
            goto end;
        }
        if (!nodegraph_tool_validate(world, run->graph)) {
            nodegraph_tool_finish(run, "invalid model graph");
            goto end;
        }
        if (!nodegraph_tool_feature_files(world, run->graph, run->output)) {
            nodegraph_tool_finish(run, "cannot export WFC feature analysis");
            goto end;
        }
        char path[4200];
        snprintf(path, sizeof(path), "%s/resolved.graph", run->output);
        if (!save_nodegraph(world, run->graph, path)) {
            nodegraph_tool_finish(run, "cannot save resolved graph");
            goto end;
        }
        if (!nodegraph_tool_open_metrics(run)) {
            nodegraph_tool_finish(run, "cannot open generation metrics");
            goto end;
        }
    }
    nodegraph_tool_generate(world, run, model_tool_start, model_tool_ready, model_tool_collect);
end:
    zox_sys_on_end();
} zoxd_system(nodegraph_tool_system);
