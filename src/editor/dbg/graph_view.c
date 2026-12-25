// --graph-view <name|biggest>: a look at one of zoxel's realm graphs in the editor's nodegraph window, then quits
//   (bsh/tools/view_graph.sh)
//  - --graph-view-out <folder>: the picture, graph_view.bmp; the graph: the biggest in the realm (seed 666), or
//    the named one (a model graph's name, i.e. "head", "clothes", "gravity cube", or the shared "sound_organ")
#define graph_view_settle 10        // frames past the realm's generation
#define graph_view_laid_out 90      // frames for the window to be laid out, its preview drawn

typedef struct {
    char out[200];
    char graph[64];    // the wanted graph's name, "biggest" for the realm's biggest one
    entity realm;
    entity root;
    byte step;
    int frames;         // in its step
} graph_view;
zoxc(GraphView, graph_view);
zox_tag(ViewGraph);         // drawing its picture (--graph-view): its system runs only then

// the realm's graph roots: nodes whose parent isn't a node, the biggest (or the named one)
static entity graph_view_pick(ecs* world, entity realm, const char* wanted) {
    if (sound_graph_organ && !strcmp(wanted, "sound_organ")) {
        return sound_graph_organ;
    }
    entity nodes[4096];
    const uint count = zox_get_children_by_id_recursive(world, realm, nodes, 4096, zox_id(Node), 0);
    entity best = 0;
    int best_count = 0;
    NodegraphViewNode walked[nodegraph_view_max];
    for (uint i = 0; i < count; i++) {
        // a graph's root: its NodeGraph, or a first node with no graph
        const entity parent = zox_get_parent(world, nodes[i]);
        if (zox_valid(parent) && zox_has(parent, Node)) {
            continue;
        }
        const entity root = get_nodegraph_root(world, nodes[i]);
        if (wanted[0] && strcmp(wanted, "biggest")) {
            char name[64];
            get_editor_entity_label(world, root, name, sizeof(name));
            if (!strcmp(name, wanted)) {
                return root;
            }
            continue;
        }
        const int size = get_nodegraph_view_nodes(world, root, walked, nodegraph_view_max);
        if (size > best_count) {
            best_count = size;
            best = root;
        }
    }
    zox_log("[graph] graph_view: [%u] nodes in the realm, the biggest graph [%i] nodes", count, best_count);
    return best;
}

static void graph_view_step(ecs* world, graph_view* view) {
    view->frames++;
    switch (view->step) {
        case 0:
            if (!zox_valid(local_game) || !zox_valid(main_app) || !get_editor_canvas(world)) {
                return;
            }
            view->realm = spawn_realm(world, local_game, 666);
            realm_generate_start(world, view->realm);
            view->step++;
            view->frames = 0;
            break;
        case 1:
            if (realm_generating(world, view->realm) || view->frames < graph_view_settle) {
                return;
            }
            view->root = graph_view_pick(world, view->realm, view->graph);
            if (!view->root) {
                zox_log("[graph] graph_view: no graph [%s] in the realm", view->graph);
                engine_end();
                return;
            }
            spawn_nodegraph_window(world, get_editor_canvas(world), view->root);
            view->step++;
            view->frames = 0;
            break;
        case 2:
            if (view->frames < graph_view_laid_out) {
                return;
            }
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/graph_view.bmp", view->out);
            view->step++;
            view->frames = 0;
            break;
        default:
            if (!zox_screenshot_request[0]) {
                engine_end();
            }
    }
}

void graph_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GraphView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(GraphView, view);
        graph_view_step(world, &view->value);
    }
    zox_sys_on_end();
} zoxd_system(graph_view_system);

static void process_launch_graph_view(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "editor"), argv)) {
            continue;
        }
        const entity e = zox_lookup(world, "graph_view");
        graph_view* view = &zox_getm(e, GraphView)->value;
        if (!strcmp(argv[1], "--graph-view")) {
            snprintf(view->graph, sizeof(view->graph), "%s", argv[2]);
            zox_add(e, ViewGraph);
        } else if (!strcmp(argv[1], "--graph-view-out")) {
            snprintf(view->out, sizeof(view->out), "%s", argv[2]);
        }
    }
}

void spawn_graph_view(ecs* world) {
    zoxd(GraphView);
    zoxd_tag(ViewGraph);
    zox_system_1(
        graph_view_system,
        zoxp_dbg_end,
        [out] editor.GraphView,
        [none] editor.ViewGraph
    );
    static const char* launch_args[] = { "--graph-view", "--graph-view-out" };
    spawn_launch_args(world, zox_lookup(world, "editor"), launch_args, 2);
    zox_on_add(process_launch_graph_view, [none] args.ArgInvoke);
    const entity e = zox_new();
    zox_set_name(e, "graph_view");
    zox_set(e, GraphView, { { .out = ".", .graph = "biggest" } });
}
