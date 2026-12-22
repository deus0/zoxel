// the graph e is in: its NodeGraph ancestor, else its topmost node (a graph that's only its first node)
entity get_nodegraph_root(ecs* world, entity e) {
    entity root = 0;
    for (int depth = 0; zox_valid(e) && depth < 1024; depth++, e = zox_get_parent(world, e)) {
        if (zox_has(e, NodeGraph)) {
            return e;
        }
        if (zox_has(e, Node)) {
            root = e;
        } else if (root) {
            break;
        }
    }
    return root;
}

typedef struct {
    entity node;
    int column;
    int row;
    int width;
    int pin_width[2];
    byte properties_open;
} NodegraphViewNode;

zoxel_dynamic_array(NodegraphViewNode)

static void nodegraph_view_add(NodegraphViewNode_array_d* nodes, entity node, int column) {
    int row = 0;
    for (size_t i = 0; i < nodes->size; i++) {
        if (nodes->data[i].node == node) {
            return;
        }
        row += nodes->data[i].column == column;
    }
    NodegraphViewNode_array_d_add(nodes, ((NodegraphViewNode) { .node = node, .column = column, .row = row }));
}

static size_t nodegraph_view_index(const NodegraphViewNode_array_d* nodes, entity node) {
    size_t i = 0;
    while (i < nodes->size && nodes->data[i].node != node) {
        i++;
    }
    return i;
}

// A shared successor goes after all its predecessors. Cyclic graphs keep the
// breadth-first layout, including their visibly backward edges.
static void nodegraph_view_rank(ecs* world, NodegraphViewNode_array_d* nodes) {
    if (!nodes->size) {
        return;
    }
    int* incoming = calloc(nodes->size, sizeof(int));
    int* rank = calloc(nodes->size, sizeof(int));
    if (!incoming || !rank) {
        free(rank);
        free(incoming);
        return;
    }
    for (size_t i = 0; i < nodes->size; i++) {
        zox_each_link(world, nodes->data[i].node, NodeLink, next) {
            incoming[nodegraph_view_index(nodes, next)]++;
        }
    }
    size_t visited = 0;
    for (; visited < nodes->size; visited++) {
        size_t i = 0;
        while (i < nodes->size && incoming[i]) {
            i++;
        }
        if (i == nodes->size) {
            break;
        }
        incoming[i] = -1;
        zox_each_link(world, nodes->data[i].node, NodeLink, next) {
            const size_t j = nodegraph_view_index(nodes, next);
            rank[j] = int_max(rank[j], rank[i] + 1);
            incoming[j]--;
        }
    }
    if (visited == nodes->size) {
        memset(incoming, 0, nodes->size * sizeof(int));
        for (size_t i = 0; i < nodes->size; i++) {
            nodes->data[i].column = rank[i];
            nodes->data[i].row = incoming[rank[i]]++;
        }
    }
    free(rank);
    free(incoming);
}

static NodegraphViewNode_array_d* nodegraph_view_collect(ecs* world, entity root) {
    NodegraphViewNode_array_d* nodes = create_NodegraphViewNode_array_d(initial_dynamic_array_size);
    if (zox_has(root, NodeGraph)) {
        zox_each_link(world, root, NodeLink, start) {
            nodegraph_view_add(nodes, start, 0);
        }
    } else if (zox_valid(root)) {
        nodegraph_view_add(nodes, root, 0);
    }
    for (size_t i = 0; i < nodes->size; i++) {
        const NodegraphViewNode node = nodes->data[i];
        zox_each_link(world, node.node, NodeLink, next) {
            nodegraph_view_add(nodes, next, node.column + 1);
        }
    }
    nodegraph_view_rank(world, nodes);
    return nodes;
}

int get_nodegraph_view_nodes(ecs* world, entity root, NodegraphViewNode* nodes, int max) {
    NodegraphViewNode_array_d* collected = nodegraph_view_collect(world, root);
    const int count = int_min(max, collected->size);
    memcpy(nodes, collected->data, count * sizeof(*nodes));
    dispose_NodegraphViewNode_array_d(collected);
    return count;
}

static void nodegraph_view_collect_loose(ecs* world, entity graph, NodegraphViewNode_array_d* nodes) {
    if (zox_has(graph, NodeGraph)) {
        const size_t linked = nodes->size;
        entity_array_d* loose = zox_children_collect(world, graph, zox_id(Node));
        for (size_t i = 0; i < loose->size; i++) {
            nodegraph_view_add(nodes, loose->data[i], 0);
        }
        dispose_entity_array_d(loose);
        for (size_t i = linked; i < nodes->size; i++) {
            const NodegraphViewNode node = nodes->data[i];
            zox_each_link(world, node.node, NodeLink, next) {
                nodegraph_view_add(nodes, next, node.column + 1);
            }
        }
    }
}

static byte nodegraph_reaches(ecs* world, entity root, entity node) {
    NodegraphViewNode_array_d* reachable = nodegraph_view_collect(world, root);
    const byte found = nodegraph_view_index(reachable, node) < reachable->size;
    dispose_NodegraphViewNode_array_d(reachable);
    return found;
}

// run as a stack: its nodes one chain from its one start
static byte nodegraph_stacked(ecs* world, entity graph) {
    return zox_has(graph, ModelGraph) || zox_has(graph, NodeGraphStacked);
}

static byte nodegraph_has_stack_room(ecs* world, entity graph) {
    if (!nodegraph_stacked(world, graph)) {
        return 1;
    }
    NodegraphViewNode_array_d* nodes = nodegraph_view_collect(world, graph);
    const byte room = nodes->size < node_stack_max;
    dispose_NodegraphViewNode_array_d(nodes);
    return room;
}

// a graph's end: nothing follows it
static byte nodegraph_terminal(ecs* world, entity node) {
    return zox_has(node, ModelEndNode) || zox_has(node, TextureOutputNode) || zox_has(node, SoundOutputNode);
}
