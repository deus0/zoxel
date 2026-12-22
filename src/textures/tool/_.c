// Exports texture pixels from the same stack used by the texture generation system.
zox_tag(TextureNodegraphTool);
static NodegraphToolRun texture_tool;

entity texture_tool_start(ecs* world, NodegraphToolRun* run) {
    const int2 size = int2_single(1 << run->depth);
    const entity texture = spawn_texture(world, prefab_texture, size);
    zox_setv(texture, Seed, run->seed + run->index);
    zox_add(texture, TextureFrames);
    if (run->snapshots) {
        zox_add(texture, StackSnapshots);
    }
    const StackValue seed = { "seed", { .i = (int) (run->seed + run->index) } };
    if (!texture_stack_run_values(world, texture, run->graph, zox_getm(texture, TextureData), size, &seed, 1)) {
        zox_loge("[nodegraph] texture graph contains a node unsupported by this module");
        zox_delete(texture);
        return 0;
    }
    return texture;
}

static byte texture_tool_ready(ecs* world, entity texture) {
    return zox_has(texture, TextureData);
}

static byte texture_tool_png(ecs* world, NodegraphToolRun* run, entity texture, int step, const char* base) {
    (void) run;
    (void) step;
    const TextureData* data = zox_get(texture, TextureData);
    const int2 size = zox_getv(texture, TextureSize);
    char path[4250];
    snprintf(path, sizeof(path), "%s.png", base);
    return data && data->length == size.x * size.y && zox_save_png_rgba(path, data->value, size.x, size.y);
}

static byte texture_tool_collect(ecs* world, NodegraphToolRun* run) {
    const lint seed = run->seed + run->index;
    const double elapsed = get_time_ms() - run->began;
    if (!nodegraph_tool_export_results(world, run, texture_tool_png)) {
        return 0;
    }
    return fprintf(run->metrics, "{\"seed\":%lld,\"depth\":%u,\"generation_ms\":%.3f}\n",
        (long long) seed, run->depth, elapsed) > 0;
}

static byte texture_tool_set(ecs* world, entity graph, char* edit) {
    const NodegraphProperty properties[] = {
        { "ColorValue", zox_id(ColorValue), tool_color },
        { "ByteValue", zox_id(ByteValue), tool_byte },
        { "IntValue", zox_id(IntValue), tool_int },
        { "FloatValue", zox_id(FloatValue), tool_float },
    };
    return nodegraph_tool_set_property(world, graph, edit, properties, sizeof(properties) / sizeof(*properties), NULL);
}

byte texture_tool_bind(ecs* world, entity graph, char* binding) {
    char* path = strchr(binding, '=');
    if (!path) {
        return 0;
    }
    *path++ = 0;
    const entity variable = find_node_variable(world, graph, binding);
    const entity shape = variable ? load_nodegraph(world, 0, path) : 0;
    if (!shape || !zox_has(shape, Shape2)) {
        zox_delete_safe(shape);
        return 0;
    }
    zox_set_link(world, variable, ValueLink, shape);
    return 1;
}

void texture_nodegraph_tool_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    NodegraphToolRun* run = &texture_tool;
    if (!run->graph) {
        run->graph = !strcmp(run->input, "template:texture-noise") ? texture_graph_noise :
            !strcmp(run->input, "template:texture-frame") ? texture_graph_frame : load_nodegraph(world, 0, run->input);
        if (!zox_valid(run->graph) || !zox_has(run->graph, TextureGraph) ||
            !zox_has(run->graph, NodeGraphStacked) || !zox_get_link(world, run->graph, NodeLink)) {
            nodegraph_tool_finish(run, "expected a texture stack graph with a start node");
            goto end;
        }
        entity nodes[node_stack_max];
        int count;
        if (!nodegraph_tool_chain(world, run->graph, nodes, &count)) {
            nodegraph_tool_finish(run, "invalid texture graph execution chain");
            goto end;
        }
        zox_add(run->graph, GraphStack);
        if (!nodegraph_tool_edits(world, run, texture_tool_set, texture_tool_bind)) {
            nodegraph_tool_finish(run, "could not apply requested texture graph edits");
            goto end;
        }
        char path[4200];
        snprintf(path, sizeof(path), "%s/resolved.graph", run->output);
        if (!save_nodegraph(world, run->graph, path) || !nodegraph_tool_open_metrics(run)) {
            nodegraph_tool_finish(run, "cannot save resolved graph or open generation metrics");
            goto end;
        }
    }
    nodegraph_tool_generate(world, run, texture_tool_start, texture_tool_ready, texture_tool_collect);
end:
    zox_sys_on_end();
} zoxd_system(texture_nodegraph_tool_system);

static void texture_tool_launch_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "textures"), argv)) {
            nodegraph_tool_launch(world, &texture_tool, zox_id(TextureNodegraphTool), argv[2]);
        }
    }
}

static void import_texture_tool(ecs* world) {
    zoxd_tag(TextureNodegraphTool);
    zox_system_immediate(texture_nodegraph_tool_system, zoxp_update, [none] textures.TextureNodegraphTool);
    static const char* launch_args[] = { "--textures-nodegraph-tool" };
    spawn_launch_args(world, zox_lookup(world, "textures"), launch_args, 1);
    zox_on_add(texture_tool_launch_event, [none] args.ArgInvoke);
}
