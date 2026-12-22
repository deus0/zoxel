#ifdef __linux__
#include <sys/resource.h>
#endif
typedef struct {
    char input[4096], output[4096], request[128];
    lint seed;
    int seeds, index, frames, frame;
    byte depth, snapshots, views;
    entity graph, target;
    FILE* metrics;
    byte failed;
    double began, startup_ms;
} NodegraphToolRun;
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

void nodegraph_tool_finish(NodegraphToolRun* run, const char* error) {
    if (error) {
        zox_loge("[nodegraph] %s", error);
        zox_exit_code = EXIT_FAILURE;
    }
    if (run->metrics) {
        if (fclose(run->metrics)) {
            zox_exit_code = EXIT_FAILURE;
        }
        run->metrics = NULL;
    }
    engine_end();
}

byte nodegraph_tool_read_request(NodegraphToolRun* run, const char* request) {
    FILE* file = request ? fopen(request, "r") : NULL;
    if (!file) {
        return 0;
    }
    uint64_t seed, seeds, depth, snapshots, views, frames;
    const byte valid = nodegraph_tool_line(file, run->input, sizeof(run->input)) &&
        nodegraph_tool_line(file, run->output, sizeof(run->output)) &&
        nodegraph_tool_number(file, INT64_MAX, &seed) &&
        nodegraph_tool_number(file, INT_MAX, &seeds) && seeds && seed <= INT64_MAX - (seeds - 1) &&
        nodegraph_tool_number(file, 7, &depth) && depth &&
        nodegraph_tool_number(file, 1, &snapshots) && nodegraph_tool_number(file, 1, &views) &&
        nodegraph_tool_number(file, UINT8_MAX, &frames) && frames;
    fclose(file);
    if (!valid) {
        return 0;
    }
    snprintf(run->request, sizeof(run->request), "%s", request);
    run->seed = seed;
    run->seeds = seeds;
    run->frames = frames;
    run->depth = depth;
    run->snapshots = snapshots;
    run->views = views;
    run->startup_ms = zox_module_start_ms ? get_time_ms() - zox_module_start_ms : 0;
    return 1;
}

void nodegraph_tool_launch(ecs* world, NodegraphToolRun* run, entity tag, const char* request) {
    zox_module_loop_requested = 1;
    if (!nodegraph_tool_read_request(run, request)) {
        nodegraph_tool_finish(run, "invalid request paths, seed range or depth");
        return;
    }
    const entity task = zox_new();
    zox_add_id(task, tag);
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

typedef entity (*nodegraph_tool_start)(ecs*, NodegraphToolRun*);
typedef byte (*nodegraph_tool_ready)(ecs*, entity);
typedef byte (*nodegraph_tool_collect)(ecs*, NodegraphToolRun*);
typedef byte (*nodegraph_tool_export)(ecs*, NodegraphToolRun*, entity, int, const char*);

byte nodegraph_tool_export_results(ecs* world, NodegraphToolRun* run, nodegraph_tool_export save) {
    char base[4200];
    const lint seed = run->seed + run->index;
    int length = snprintf(base, sizeof(base), "%s/seed-%lld", run->output, (long long) seed);
    if (run->frames > 1) {
        length += snprintf(base + length, sizeof(base) - length, "-frame-%03i", run->frame);
    }
    if (!save(world, run, run->target, 0, base)) {
        return 0;
    }
    if (!run->snapshots) {
        return 1;
    }
    entity snapshots[node_stack_max];
    int count;
    if (!node_snapshots_in_order(world, run->graph, run->target, snapshots, &count)) {
        zox_loge("[nodegraph] missing or unexpected snapshots");
        return 0;
    }
    for (int step = 0; step < count; step++) {
        snprintf(base + length, sizeof(base) - length, "-step-%02i", step + 1);
        if (!save(world, run, snapshots[step], step + 1, base)) {
            return 0;
        }
    }
    return 1;
}

byte nodegraph_tool_open_metrics(NodegraphToolRun* run) {
    char path[4200];
    snprintf(path, sizeof(path), "%s/metrics.jsonl", run->output);
    run->metrics = fopen(path, "w");
    return run->metrics != NULL;
}

void nodegraph_tool_generate(ecs* world, NodegraphToolRun* run,
    nodegraph_tool_start start, nodegraph_tool_ready ready, nodegraph_tool_collect collect)
{
    if (run->target) {
        if (!ready(world, run->target)) {
            return;
        }
        if (!collect(world, run)) {
            nodegraph_tool_finish(run, "cannot export generated content");
            return;
        }
        zox_delete(run->target);
        run->target = 0;
        if (++run->frame == run->frames) {
            run->frame = 0;
            run->index++;
        }
    }
    if (run->index == run->seeds) {
        const byte measured = nodegraph_tool_process_metrics(run);
        nodegraph_tool_finish(run, !measured ? "cannot export process metrics" :
            run->failed ? "generation failed for one or more seeds. See metrics.jsonl" : NULL);
        return;
    }
    run->began = get_time_ms();
    run->target = start(world, run);
    if (!run->target) {
        nodegraph_tool_finish(run, "cannot start graph generation");
    }
}

#include "edit.c"

byte nodegraph_tool_chain(ecs* world, entity graph, entity* nodes, int* count) {
    *count = 0;
    for (entity previous = graph; previous;) {
        if (zox_get_links_count(world, previous, NodeLink) > 1) {
            zox_loge("[nodegraph] execution chain branches after step %i", *count);
            return 0;
        }
        const entity node = zox_get_link(world, previous, NodeLink);
        if (!node) {
            break;
        }
        if (*count == node_stack_max || !zox_valid(node) || !zox_has(node, Node)) {
            return 0;
        }
        for (int i = 0; i < *count; i++) {
            if (nodes[i] == node) {
                zox_loge("[nodegraph] execution chain cycles back to step %i", i + 1);
                return 0;
            }
        }
        nodes[(*count)++] = node;
        previous = node;
    }
    return *count > 0;
}

// a stack graph (kind its content tag) opened for a run, a built in one or its input's: its chain checked, its edits
//  applied, saved resolved. 0 finishes the run
byte nodegraph_tool_open_stack(ecs* world, NodegraphToolRun* run, entity built_in, entity kind,
    byte (*set)(ecs*, entity, char*), byte (*bind)(ecs*, entity, char*))
{
    run->graph = built_in ? built_in : load_nodegraph(world, 0, run->input);
    if (!zox_valid(run->graph) || !zox_has_id(run->graph, kind) || !zox_has(run->graph, NodeGraphStacked) ||
        !zox_get_link(world, run->graph, NodeLink)) {
        nodegraph_tool_finish(run, "expected a stack graph of this module with a start node");
        return 0;
    }
    entity nodes[node_stack_max];
    int count;
    if (!nodegraph_tool_chain(world, run->graph, nodes, &count)) {
        nodegraph_tool_finish(run, "invalid graph execution chain");
        return 0;
    }
    zox_add(run->graph, GraphStack);
    if (!nodegraph_tool_edits(world, run, set, bind)) {
        nodegraph_tool_finish(run, "could not apply requested graph edits");
        return 0;
    }
    char path[4200];
    snprintf(path, sizeof(path), "%s/resolved.graph", run->output);
    if (!save_nodegraph(world, run->graph, path) || !nodegraph_tool_open_metrics(run)) {
        nodegraph_tool_finish(run, "cannot save resolved graph or open generation metrics");
        return 0;
    }
    return 1;
}
