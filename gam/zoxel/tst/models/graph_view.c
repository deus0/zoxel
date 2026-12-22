// tool: graph_view, a look at one of zoxel's realm graphs in the editor's nodegraph window (a capture, not a check)
//  - a realm of its own on the menus, generated; the biggest graph in it (its most nodes), or zox_tst_graph=<name>
//    for the first whose root is named it (a model graph's name, i.e. "head", "clothes", "gravity cube"),
//    or one every realm shares ("sound_organ")
//  - opens the nodegraph window on it, saves tst/graph_view.bmp
//  - run: bash bsh/tool.sh view_graph
static entity zox_tst_graph_view_realm, zox_tst_graph_view_root;

// the realm's graph roots: nodes whose parent isn't a node, the biggest (or the named one)
static entity zox_tst_graph_view_pick(ecs* world, entity realm) {
    const char* wanted = getenv("zox_tst_graph");
    if (sound_graph_organ && wanted && !strcmp(wanted, "sound_organ")) {
        return sound_graph_organ;
    }
    static entity nodes[4096];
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
        if (wanted && wanted[0]) {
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
    zox_log("[tst] graph_view: [%u] nodes in the realm, the biggest graph [%i] nodes", count, best_count);
    return best;
}

byte zox_tst_graph_view_ready(ecs* world) {
    static int step, frames;
    zox_tst_progress(step);
    frames++;
    switch (step) {
        case 0:
            zox_tst_waiting = "the game and app to spawn a realm into";
            if (!zox_valid(local_game) || !zox_valid(main_app) || !get_editor_canvas(world)) {
                return 0;
            }
            zox_tst_graph_view_realm = spawn_realm(world, local_game, 666);
            realm_generate_start(world, zox_tst_graph_view_realm);
            break;
        case 1:
            zox_tst_waiting = "the realm to generate, then a graph in it";
            if (realm_generating(world, zox_tst_graph_view_realm) || frames < 10) {
                return 0;
            }
            zox_tst_graph_view_root = zox_tst_graph_view_pick(world, zox_tst_graph_view_realm);
            if (!zox_tst_graph_view_root) {
                zox_tst_check(0, "no graph in the realm");
                return 1;
            }
            spawn_nodegraph_window(world, get_editor_canvas(world), zox_tst_graph_view_root);
            break;
        case 2:
            zox_tst_waiting = "the window laid out, its preview drawn";
            if (frames < 90) {
                return 0;
            }
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("graph_view.bmp"));
            break;
        default:
            zox_tst_waiting = "the screenshot";
            return !zox_screenshot_request[0];
    }
    step++;
    frames = 0;
    return 0;
}
