// Exports a sound graph's sound and each step's signal as wavs (bash bsh/tool.sh nodegraph): its preview's
//  (sys/preview.c); bsh/tools/wav_check.c checks and draws them
zox_tag(SoundNodegraphTool);
static NodegraphToolRun sound_tool;

static entity sound_tool_start(ecs* world, NodegraphToolRun* run) {
    const entity e = spawn_sound_preview(world, run->graph, 0, run->seed + run->index);
    if (!e) {
        zox_loge("[nodegraph] sound graph contains a node unsupported by this module");
    }
    return e;
}

static byte sound_tool_ready(ecs* world, entity preview) {
    return zox_has(preview, StackSnapshots);
}

static byte sound_tool_collect(ecs* world, NodegraphToolRun* run) {
    const double elapsed = get_time_ms() - run->began;
    const lint seed = run->seed + run->index;
    entity snapshots[node_stack_max];
    int steps = 0;
    byte saved = node_snapshots_in_order(world, run->graph, run->target, snapshots, &steps);
    for (int step = run->snapshots ? 0 : steps - 1; step < steps && saved; step++) {
        const SoundData* data = zox_get(snapshots[step], SoundData);
        char path[4250];
        if (run->snapshots) {
            snprintf(path, sizeof(path), "%s/seed-%lld-step-%02i.wav", run->output, (long long) seed, step + 1);
            saved = save_wav(path, data->value, data->length);
        }
        if (step == steps - 1) {
            snprintf(path, sizeof(path), "%s/seed-%lld.wav", run->output, (long long) seed);
            saved &= save_wav(path, data->value, data->length);
        }
    }
    return saved && fprintf(run->metrics, "{\"seed\":%lld,\"steps\":%i,\"generation_ms\":%.3f}\n", (long long) seed,
        steps, elapsed) > 0;
}

static byte sound_tool_set(ecs* world, entity graph, char* edit) {
    const NodegraphProperty properties[] = { { "FloatValue", zox_id(FloatValue), tool_float } };
    return nodegraph_tool_set_property(world, graph, edit, properties, 1, NULL);
}

void sound_nodegraph_tool_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    NodegraphToolRun* run = &sound_tool;
    const entity built_in = !strcmp(run->input, "template:sound-organ") ? sound_graph_organ : 0;
    if (run->graph || nodegraph_tool_open_stack(world, run, built_in, zox_id(SoundGraph), sound_tool_set, NULL)) {
        nodegraph_tool_generate(world, run, sound_tool_start, sound_tool_ready, sound_tool_collect);
    }
    zox_sys_on_end();
} zoxd_system(sound_nodegraph_tool_system);

static void sound_tool_launch_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "sounds"), argv) &&
            !strcmp(argv[1], "--sounds-nodegraph-tool"))
        {
            nodegraph_tool_launch(world, &sound_tool, zox_id(SoundNodegraphTool), argv[2]);
        }
    }
}

static void import_sound_tool(ecs* world) {
    zoxd_tag(SoundNodegraphTool);
    zox_system_immediate(sound_nodegraph_tool_system, zoxp_update, [none] sounds.SoundNodegraphTool);
    zox_on_add(sound_tool_launch_event, [none] args.ArgInvoke);
}
