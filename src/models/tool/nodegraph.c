// The isolated module's tool drives the normal model stack and its workers.
#ifdef __linux__
#include <sys/resource.h>
#endif
zox_tag(NodegraphTool);

typedef struct {
    char input[4096], output[4096], request[128];
    lint seed;
    int seeds, index;
    byte depth, snapshots, views;
    entity graph, model;
    FILE* metrics;
    byte* comparison;
    byte failed;
    double began, startup_ms;
} NodegraphToolRun;

static NodegraphToolRun nodegraph_tool;

static byte nodegraph_tool_line(FILE* file, char* text, int size) {
    if (!fgets(text, size, file)) {
        return 0;
    }
    char* newline = strchr(text, '\n');
    if (!newline) {
        return 0;
    }
    *newline = 0;
    return text[0] != 0;
}

static byte nodegraph_tool_number(FILE* file, uint64_t maximum, uint64_t* value) {
    char text[32], *end;
    if (!nodegraph_tool_line(file, text, sizeof(text)) || text[0] < '0' || text[0] > '9') {
        return 0;
    }
    errno = 0;
    const uint64_t parsed = strtoull(text, &end, 10);
    if (errno || *end || parsed > maximum) {
        return 0;
    }
    *value = parsed;
    return 1;
}

static void nodegraph_tool_finish(const char* error) {
    if (error) {
        zox_loge("[nodegraph] %s", error);
        zox_exit_code = EXIT_FAILURE;
    }
    if (nodegraph_tool.metrics) {
        if (fclose(nodegraph_tool.metrics)) {
            zox_exit_code = EXIT_FAILURE;
        }
        nodegraph_tool.metrics = NULL;
    }
    free(nodegraph_tool.comparison);
    nodegraph_tool.comparison = NULL;
    engine_end();
}

// Bound the atlas memory for long batches by grouping each 64 seeds into a page.
static byte nodegraph_tool_compare(NodegraphToolRun* run, const byte* rgb, int side) {
    enum { columns_max = 8, page_size = 64 };
    const int slot = run->index % page_size;
    const int remaining = run->seeds - (run->index - slot);
    const int count = remaining < page_size ? remaining : page_size;
    const int columns = count < columns_max ? count : columns_max;
    const int width = columns * side;
    const int height = ((count + columns - 1) / columns) * side;
    if (!run->comparison) {
        run->comparison = calloc((size_t) width * height, 3);
        if (!run->comparison) return 0;
    }
    const int x = (slot % columns) * side;
    const int y = (slot / columns) * side;
    for (int row = 0; row < side; row++) {
        memcpy(run->comparison + 3 * ((y + row) * width + x), rgb + 3 * row * side, 3 * side);
    }
    if (slot + 1 < count) return 1;
    char path[4250];
    const int page = run->index / page_size;
    if (page) {
        snprintf(path, sizeof(path), "%s/comparison-%i.png", run->output, page + 1);
    } else {
        snprintf(path, sizeof(path), "%s/comparison.png", run->output);
    }
    const byte saved = zox_save_png(path, run->comparison, width, height);
    free(run->comparison);
    run->comparison = NULL;
    return saved;
}

static void nodegraph_tool_launch(ecs* world, const char* request) {
    zox_module_loop_requested = 1;
    FILE* file = fopen(request, "r");
    if (!file) {
        nodegraph_tool_finish("cannot open tool request");
        return;
    }
    NodegraphToolRun* run = &nodegraph_tool;
    uint64_t seed, seeds, depth, snapshots, views;
    const byte valid = nodegraph_tool_line(file, run->input, sizeof(run->input)) &&
        nodegraph_tool_line(file, run->output, sizeof(run->output)) &&
        nodegraph_tool_number(file, INT64_MAX, &seed) &&
        nodegraph_tool_number(file, INT_MAX, &seeds) && seeds && seed <= INT64_MAX - (seeds - 1) &&
        nodegraph_tool_number(file, 7, &depth) && depth &&
        nodegraph_tool_number(file, 1, &snapshots) && nodegraph_tool_number(file, 1, &views);
    fclose(file);
    if (!valid) {
        nodegraph_tool_finish("invalid request paths, seed range or depth");
        return;
    }
    snprintf(run->request, sizeof(run->request), "%s", request);
    run->seed = seed;
    run->seeds = seeds;
    run->depth = depth;
    run->snapshots = snapshots;
    run->views = views;
    run->startup_ms = zox_module_start_ms ? get_time_ms() - zox_module_start_ms : 0;
    const entity task = zox_new();
    zox_add(task, NodegraphTool);
}

static byte nodegraph_tool_export(ecs* world, entity model, lint seed, int step) {
    const VoxelNode* tree = zox_get(model, VoxelNode);
    const ColorRGBs* palette = zox_get(model, ColorRGBs);
    const byte depth = zox_getv(model, NodeDepth);
    const int3 bounds = zox_getv(model, ChunkSize);
    char base[4200], path[4250];
    if (step) {
        snprintf(base, sizeof(base), "%s/seed-%lld-step-%02i", nodegraph_tool.output, (long long) seed, step);
    } else {
        snprintf(base, sizeof(base), "%s/seed-%lld", nodegraph_tool.output, (long long) seed);
    }
    if (!tree || !palette || palette->length > UINT8_MAX || get_max_value_VoxelNode(tree) > palette->length) {
        zox_loge("[nodegraph] seed %lld step %i has voxel indices outside its palette", (long long) seed, step);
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

    const int side = octree_size(depth);
    const int2 size = { side, side };
    color* pixels = calloc(side * side, sizeof(color));
    byte* rgb = malloc((size_t) side * side * 3);
    const byte directions[] = { direction_front, direction_right, direction_up };
    const char* names[] = { "", "-right", "-top" };
    byte saved = pixels && rgb;
    for (int view = 0; view < (nodegraph_tool.views ? 3 : 1) && saved; view++) {
        generate_vox_texture(pixels, size, tree, palette->value, directions[view], depth, int2_zero,
            size, (color) { 32, 32, 32, 255 }, NULL, 0);
        for (int i = 0; i < side * side; i++) {
            rgb[3 * i] = pixels[i].r;
            rgb[3 * i + 1] = pixels[i].g;
            rgb[3 * i + 2] = pixels[i].b;
        }
        snprintf(path, sizeof(path), "%s%s.png", base, names[view]);
        saved = zox_save_png(path, rgb, side, side);
        if (saved && !step && !view && nodegraph_tool.seeds > 1) {
            saved = nodegraph_tool_compare(&nodegraph_tool, rgb, side);
        }
    }
    free(rgb);
    free(pixels);
    return saved;
}

static byte nodegraph_tool_collect(ecs* world, NodegraphToolRun* run) {
    const lint seed = run->seed + run->index;
    const double elapsed = get_time_ms() - run->began;
    if (!nodegraph_tool_export(world, run->model, seed, 0)) {
        return 0;
    }
    if (run->snapshots) {
        const GraphStack* stack = zox_get(run->graph, GraphStack);
        for (int step = 0; stack && step < stack->count; step++) {
            int found = 0;
            iter snapshots = zox_children(world, run->model);
            while (zox_children_next(snapshots)) {
                for (int i = 0; i < snapshots.count; i++) {
                    const entity snapshot = snapshots.entities[i];
                    if (zox_has(snapshot, NodeSnapshot) &&
                        zox_get_link(world, snapshot, SnapshotOfLink) == stack->steps[step].node) {
                        if (step + 1 == stack->count) {
                            // The end step can defer its bounds update until the stack system returns.
                            *zox_getm(snapshot, ChunkSize) = *zox_get(run->model, ChunkSize);
                        }
                        if (++found > 1 || !nodegraph_tool_export(world, snapshot, seed, step + 1)) {
                            zox_children_end(snapshots);
                            return 0;
                        }
                    }
                }
            }
            if (!found) {
                zox_loge("[nodegraph] missing snapshot for step %i", step + 1);
                return 0;
            }
        }
    }
    const ModelRunReport* report = zox_get(run->model, ModelRunReport);
    if (report->stage_export_failed) return 0;
    if (report->failures) run->failed = 1;
    return fprintf(run->metrics, "{\"seed\":%lld,\"depth\":%i,\"generation_ms\":%.3f,"
        "\"wfc_attempts\":%u,\"wfc_fallbacks\":%u,\"wfc_failures\":%u,\"peak_wave_bytes\":%zu,\"wfc_ms\":%.3f,"
        "\"feature_sites\":%u,\"feature_matches\":%u,\"feature_on_site\":%u,"
        "\"solid_voxels\":%u,\"largest_piece_voxels\":%u,\"occupancy_hash\":\"%016llx\","
        "\"hierarchy_solved\":%u,\"hierarchy_skipped\":%u,\"structure_overlap\":%u,\"structure_union\":%u}\n",
        (long long) seed, run->depth, elapsed, report->attempts, report->fallbacks, report->failures,
        report->peak_wave_bytes, report->wfc_ms, report->feature_sites, report->feature_matches, report->feature_on_site,
        report->solid, report->largest_piece, (unsigned long long) report->occupancy_hash,
        report->hierarchy_solved, report->hierarchy_skipped, report->structure_overlap, report->structure_union) > 0;
}

static byte nodegraph_tool_process_metrics(const NodegraphToolRun* run) {
    char path[4200];
    snprintf(path, sizeof(path), "%s/process.json", run->output);
    FILE* file = fopen(path, "w");
    if (!file) return 0;
    fprintf(file, "{\"startup_ms\":%.3f,\"snapshots\":%s,\"peak_rss_kib\":",
        run->startup_ms, run->snapshots ? "true" : "false");
#ifdef __linux__
    struct rusage usage;
    if (!getrusage(RUSAGE_SELF, &usage)) {
        fprintf(file, "%ld", usage.ru_maxrss);
    } else
#endif
    {
        fputs("null", file);
    }
    const byte written = fputs("}\n", file) >= 0 && !ferror(file);
    return fclose(file) == 0 && written;
}

static byte nodegraph_tool_edit(ecs* world, NodegraphToolRun* run) {
    FILE* request = fopen(run->request, "r");
    if (!request) return 0;
    char line[8192];
    for (int i = 0; i < 7; i++) {
        if (!nodegraph_tool_line(request, line, sizeof(line))) {
            fclose(request);
            return 0;
        }
    }
    while (fgets(line, sizeof(line), request)) {
        char* newline = strchr(line, '\n');
        if (!newline) {
            fclose(request);
            return 0;
        }
        *newline = 0;
        char edit[sizeof(line)];
        memcpy(edit, line, (size_t) (newline - line) + 1);
        byte ok;
        if (!strncmp(line, "set ", 4)) {
            ok = nodegraph_tool_set(world, run->graph, edit + 4);
        } else if (!strncmp(line, "bind ", 5)) {
            ok = nodegraph_tool_bind(world, run->graph, edit + 5);
        } else {
            ok = 0;
        }
        if (!ok) {
            zox_loge("[nodegraph] invalid edit or binding [%s]", line);
            fclose(request);
            return 0;
        }
    }
    return fclose(request) == 0;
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
        zox_id(ModelCellsNode), zox_id(ModelRingsNode), zox_id(ModelBandNode), zox_id(ModelHueNode), zox_id(ModelStemsNode),
    };
    memcpy(kinds, supported, sizeof(supported));
    return sizeof(supported) / sizeof(*supported);
}

static byte nodegraph_tool_validate(ecs* world, entity graph) {
    entity kinds[64], visited[node_stack_max];
    const int kinds_count = nodegraph_tool_kinds(kinds);
    int count = 0;
    for (entity previous = graph; previous;) {
        if (zox_get_links_count(world, previous, NodeLink) > 1) {
            zox_loge("[nodegraph] execution chain branches after step %i", count);
            return 0;
        }
        const entity node = zox_get_link(world, previous, NodeLink);
        if (!node) break;
        if (count == node_stack_max || !zox_valid(node)) return 0;
        for (int i = 0; i < count; i++) {
            if (visited[i] == node) {
                zox_loge("[nodegraph] execution chain cycles back to step %i", i + 1);
                return 0;
            }
        }
        visited[count++] = node;
        int matches = 0;
        for (int i = 0; i < kinds_count; i++) matches += zox_has_id(node, kinds[i]);
        if (matches != 1) {
            zox_loge("[nodegraph] unsupported or ambiguous node kind at step %i", count);
            return 0;
        }
        previous = node;
    }
    if (!count) return 0;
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
            properties[i].name, nodegraph_tool_type_name(properties[i].type));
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
    if (!strcmp(input, "template:wfc2")) {
        const entity graph = spawn_model_nodegraph_wfc2(world, 0, "wfc2", 0, 0, wfc2_shaped,
            wfc_rule_target_volume | wfc_rule_features | wfc_rule_air_border | wfc_rule_one_piece,
            byte3_zero, byte3_zero);
        const entity guide = spawn_node_variable(world, graph, "guide");
        wire_node_input(world, zox_get_link(world, graph, NodeLink), zox_id(PinShape), guide);
        return graph;
    }
    if (!strcmp(input, "template:shape-box")) {
        return spawn_shape3_box(world, byte3_zero, byte3_single(octree_size(depth)));
    }
    return load_nodegraph(world, 0, input);
}

void nodegraph_tool_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    NodegraphToolRun* run = &nodegraph_tool;
    if (!run->graph) {
        if (!strcmp(run->input, "-")) {
            nodegraph_tool_finish(nodegraph_tool_schema(world, run) ? NULL : "cannot export schema");
            goto end;
        }
        run->graph = nodegraph_tool_open(world, run->input, run->depth);
        if (!strcmp(run->input, "template:shape-box")) {
            char path[4200];
            snprintf(path, sizeof(path), "%s/resolved.graph", run->output);
            nodegraph_tool_finish(save_nodegraph(world, run->graph, path) ? NULL : "cannot save shape graph");
            goto end;
        }
        if (!zox_valid(run->graph) || !zox_has(run->graph, ModelGraph) ||
            !zox_get_link(world, run->graph, NodeLink)) {
            nodegraph_tool_finish("expected a model graph with a start node");
            goto end;
        }
        if (!nodegraph_tool_edit(world, run)) {
            nodegraph_tool_finish("could not apply requested graph edits");
            goto end;
        }
        if (!nodegraph_tool_validate(world, run->graph)) {
            nodegraph_tool_finish("invalid model graph");
            goto end;
        }
        if (!nodegraph_tool_feature_files(world, run->graph, run->output)) {
            nodegraph_tool_finish("cannot export WFC feature analysis");
            goto end;
        }
        char path[4200];
        snprintf(path, sizeof(path), "%s/resolved.graph", run->output);
        if (!save_nodegraph(world, run->graph, path)) {
            nodegraph_tool_finish("cannot save resolved graph");
            goto end;
        }
        snprintf(path, sizeof(path), "%s/metrics.jsonl", run->output);
        run->metrics = fopen(path, "w");
        if (!run->metrics) {
            nodegraph_tool_finish("cannot open generation metrics");
            goto end;
        }
    }
    if (run->model) {
        if (zox_has(run->model, Generating)) {
            goto end;
        }
        if (!nodegraph_tool_collect(world, run)) {
            nodegraph_tool_finish("cannot export generated model");
            goto end;
        }
        zox_delete(run->model);
        run->model = 0;
        run->index++;
    }
    if (run->index == run->seeds) {
        const byte measured = nodegraph_tool_process_metrics(run);
        nodegraph_tool_finish(!measured ? "cannot export process metrics" :
            run->failed ? "WFC failed for one or more seeds. See metrics.jsonl" : NULL);
        goto end;
    }
    run->model = zox_ins(world, prefab_vox_data);
    zox_set(run->model, ModelRunReport, { .stage_folder = run->snapshots ? run->output : NULL });
    zox_setv(run->model, NodeDepth, run->depth);
    zox_setv(run->model, ChunkSize, int3_single(octree_size(run->depth)));
    zox_setv(run->model, Seed, run->seed + run->index);
    initialize_voxel_lock(world, run->model);
    if (run->snapshots) {
        zox_add(run->model, StackSnapshots);
    }
    run->began = get_time_ms();
    model_graph_run(world, run->graph, run->model);
end:
    zox_sys_on_end();
} zoxd_system(nodegraph_tool_system);
