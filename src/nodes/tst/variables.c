// tst: node_variables, a graph's variables are defaults, a process has its own value only once it writes one
//  - reads: the process's own value, else its graph's default, 0 for a name neither has
//  - a write makes the process's own value once (linked to the graph's), the graph's default and other processes unchanged
//  - a graph can't be written as a process (graphs are shared, unchanged while running)
//  - an override (node_variable_override) makes one only where it differs from the graph's, none of a wrong type
//  - deleting a process deletes its values, deleting the graph its variables and nodes
static void zox_tst_node_variables_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "tst_graph");
    const entity start = spawn_node_leaf(world, prefab_node);
    new_link_single_node(world, graph, start);
    const entity count = spawn_node_variable(world, graph, "count");
    zox_setv(count, IntValue, 5);
    const entity size = spawn_node_variable(world, graph, "size");
    zox_setv(size, Int3Value, ((int3) { 1, 2, 3 }));
    const entity a = spawn_process(world, graph, 0);
    const entity b = spawn_process(world, graph, 0);
    zox_tst_check(zox_get_link(world, a, NodeLink) == start, "a process from no start didn't begin at the graph's first");
    zox_tst_check(node_variable(world, a, "count") == count && node_variable(world, a, "size") == size,
        "a process didn't read its graph's defaults");
    zox_tst_check(!node_variable(world, a, "missing"), "a variable neither has was found");
    entity owned[4];
    zox_tst_check(!zox_get_children_by_id(world, a, owned, 4, zox_id(NodeVariable)), "reading made the process values of its own");
    const entity own = node_variable_write(world, a, "count");
    zox_tst_check(own && own != count, "writing didn't make the process its own value");
    if (!own) {
        return;
    }
    zox_setv(own, IntValue, 7);
    zox_tst_check(node_variable(world, a, "count") == own && zox_getv(own, IntValue) == 7, "the process didn't read its own value");
    zox_tst_check(zox_get_link(world, own, VariableLink) == count, "its value isn't linked to the graph's variable");
    zox_tst_check(node_variable_write(world, a, "count") == own, "writing again made a second value");
    zox_tst_check(zox_getv(count, IntValue) == 5, "writing changed the graph's default to [%i]", zox_getv(count, IntValue));
    zox_tst_check(node_variable(world, b, "count") == count, "another process read the first one's value");
    zox_tst_check(!node_variable_write(world, graph, "count"), "a graph was written as a process");
    // overrides: only a value that differs gets its own, a wrong type none (and an error)
    const int same = 5, other = 9;
    const float wrong = 1;
    zox_tst_check(!node_variable_override(world, b, "count", zox_id(IntValue), &same, sizeof(int)) &&
        node_variable(world, b, "count") == count, "an override the same as its graph's made a value");
    const entity overridden = node_variable_override(world, b, "count", zox_id(IntValue), &other, sizeof(int));
    zox_tst_check(overridden && node_variable(world, b, "count") == overridden && zox_getv(overridden, IntValue) == 9 &&
        zox_getv(count, IntValue) == 5, "a differing override wasn't the process's own");
    zox_tst_check(!node_variable_override(world, b, "count", zox_id(FloatValue), &wrong, sizeof(float)) &&
        !node_variable_override(world, b, "missing", zox_id(IntValue), &other, sizeof(int)),
        "an override of the wrong type, or of a variable its graph hasn't, made a value");
    {
        zox_defer_begin();
        zox_delete(a);
        zox_delete(b);
        zox_defer_end();
    }
    zox_tst_check(!zox_valid(own) && zox_valid(count), "deleting a process didn't delete just its own values");
    {
        zox_defer_begin();
        zox_delete(graph);
        zox_defer_end();
    }
    zox_tst_check(!zox_valid(count) && !zox_valid(size) && !zox_valid(start), "deleting the graph left its variables or nodes");
}

// tst: node_variables_run, nodes read and write a process's variables as it walks
//  - a graph a -> b -> c, each node adds one to "count" (default 0): each reads what the one before wrote, 0 1 2
//  - two processes on the graph at once count apart; the graph's default, nodes and links unchanged after
//  - a third, its count written to 10 before it begins (a caller's input): it reads 10 11 12
static entity zox_tst_variables_graph = 0;
static entity zox_tst_variables_nodes[3];
static entity zox_tst_variables_processes[3];
static int zox_tst_variables_reads[3][4];
static int zox_tst_variables_read_count[3];

static void zox_tst_node_variables_begin(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity process = it->entities[i];
        if (!zox_tst_variables_graph || zox_get_link(world, process, NodeGraphLink) != zox_tst_variables_graph) {
            continue;
        }
        const int p = process == zox_tst_variables_processes[1] ? 1 : process == zox_tst_variables_processes[2] ? 2 : 0;
        const entity count = node_variable(world, process, "count");
        const int value = count ? zox_getv(count, IntValue) : -1;
        if (zox_tst_variables_read_count[p] < 4) {
            zox_tst_variables_reads[p][zox_tst_variables_read_count[p]++] = value;
        }
        const entity own = node_variable_write(world, process, "count");   // zox_setv uses its entity more than once
        zox_setv(own, IntValue, value + 1);
        delayed_node_end(world, process);
    }
}

static byte zox_tst_node_variables_run_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_tst_node_prefabs_ready(world)) {
            return 0;
        }
        zox_tst_variables_graph = spawn_nodegraph(world, 0, "tst_counting");
        entity previous = zox_tst_variables_graph;
        for (int i = 0; i < 3; i++) {
            zox_tst_variables_nodes[i] = spawn_node_leaf(world, prefab_node);
            new_link_single_node(world, previous, zox_tst_variables_nodes[i]);
            previous = zox_tst_variables_nodes[i];
        }
        const entity count = spawn_node_variable(world, zox_tst_variables_graph, "count");
        zox_setv(count, IntValue, 0);
        zox_tst_variables_processes[0] = spawn_process(world, zox_tst_variables_graph, 0);
        zox_tst_variables_processes[1] = spawn_process(world, zox_tst_variables_graph, 0);
        zox_tst_variables_processes[2] = spawn_process(world, zox_tst_variables_graph, 0);
        const entity input = node_variable_write(world, zox_tst_variables_processes[2], "count");
        zox_setv(input, IntValue, 10);
        step++;
        return 0;
    }
    zox_tst_waiting = "the processes to count through the graph and exit";
    return !zox_valid(zox_tst_variables_processes[0]) && !zox_valid(zox_tst_variables_processes[1]) &&
        !zox_valid(zox_tst_variables_processes[2]);
}

static void zox_tst_node_variables_run_check(ecs* world) {
    for (int p = 0; p < 3; p++) {
        const int first = p == 2 ? 10 : 0;
        zox_tst_check(zox_tst_variables_read_count[p] == 3, "process [%i] ran [%i] nodes, not 3", p, zox_tst_variables_read_count[p]);
        for (int i = 0; i < zox_tst_variables_read_count[p] && i < 3; i++) {
            zox_tst_check(zox_tst_variables_reads[p][i] == first + i, "process [%i]'s node [%i] read [%i], not [%i]",
                p, i, zox_tst_variables_reads[p][i], first + i);
        }
    }
    const entity graph = zox_tst_variables_graph;
    const entity count = find_node_variable(world, graph, "count");
    zox_tst_check(count && zox_getv(count, IntValue) == 0, "the run changed the graph's default");
    const entity* n = zox_tst_variables_nodes;
    zox_tst_check(zox_get_link(world, graph, NodeLink) == n[0] && zox_get_link(world, n[0], NodeLink) == n[1] &&
        zox_get_link(world, n[1], NodeLink) == n[2] && !zox_get_link(world, n[2], NodeLink), "the run changed the graph's links");
    entity variables[4];
    zox_tst_check(zox_get_children_by_id(world, graph, variables, 4, zox_id(NodeVariable)) == 1, "the run added variables to the graph");
    zox_tst_variables_graph = 0;
    zox_delete(graph);
}

// tst: node_graph_starts, a graph with two starts: a process from each walks its own way in
//  - from no start: the graph's first (s1 -> s1b); from s2: s2, then the end
static entity zox_tst_starts_nodes[3];
static entity zox_tst_starts_processes[2];
static entity zox_tst_starts_graph = 0;

static byte zox_tst_node_graph_starts_ready(ecs* world) {
    static int step;
    entity* n = zox_tst_starts_nodes;
    entity* p = zox_tst_starts_processes;
    zox_tst_progress(step);
    switch (step) {
        case 0:
            if (!zox_tst_node_prefabs_ready(world)) {
                return 0;
            }
            zox_tst_starts_graph = spawn_nodegraph(world, 0, "tst_starts");
            for (int i = 0; i < 3; i++) {
                n[i] = spawn_node_leaf(world, prefab_node);
            }
            new_link_single_node(world, zox_tst_starts_graph, n[0]);
            new_link_single_node(world, n[0], n[1]);
            new_link_single_node(world, zox_tst_starts_graph, n[2]);
            p[0] = spawn_process(world, zox_tst_starts_graph, 0);
            p[1] = spawn_process(world, zox_tst_starts_graph, n[2]);
            break;
        case 1:
            zox_tst_waiting = "each process at its start";
            if (zox_tst_nodes_current(world, p[0]) != n[0] || zox_tst_nodes_current(world, p[1]) != n[2]) {
                return 0;
            }
            delayed_node_end(world, p[0]);
            delayed_node_end(world, p[1]);
            break;
        case 2:
            zox_tst_waiting = "the first process on to s1b, the second to exit";
            if (zox_tst_nodes_current(world, p[0]) != n[1] || zox_valid(p[1])) {
                return 0;
            }
            delayed_node_end(world, p[0]);
            break;
        default:
            zox_tst_waiting = "the first process to exit";
            return !zox_valid(p[0]);
    }
    step++;
    return 0;
}

static void zox_tst_node_graph_starts_check(ecs* world) {
    const entity graph = zox_tst_starts_graph;
    zox_tst_check(zox_get_link_index(world, graph, NodeLink, 0) == zox_tst_starts_nodes[0] &&
        zox_get_link_index(world, graph, NodeLink, 1) == zox_tst_starts_nodes[2], "the graph didn't keep both starts");
    zox_tst_check(zox_get_parent(world, zox_tst_starts_nodes[2]) == graph, "a start isn't owned by its graph");
    zox_defer_begin();
    zox_delete(graph);
    zox_defer_end();
    for (int i = 0; i < 3; i++) {
        zox_tst_check(!zox_valid(zox_tst_starts_nodes[i]), "deleting the graph left node [%i]", i);
    }
}

// tst: node_inputs, a node's named inputs: wired to a graph variable, or holding their own reference
//  - "outer" wired to the graph's "shape" variable (a reference to a), "inner" its own reference (b)
//  - a process reads a through the variable, b from the input; a role it hasn't is 0
//  - a process with its own "shape" (a reference to c) reads c, another still a; the graph's still a
//  - a second node's input wired to the first's output "made": a process that wrote it (d) reads d, one that didn't 0
//  - an output in place (spawn_node_output_in_place): read through to its node's input, no values; its own first
static void zox_tst_node_inputs_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "tst_inputs");
    const entity node = spawn_node_leaf(world, prefab_node);
    new_link_single_node(world, graph, node);
    const entity a = zox_new(), b = zox_new(), c = zox_new();
    const entity shape = spawn_node_variable(world, graph, "shape");
    zox_link(world, shape, ValueLink, a);
    spawn_node_input(world, node, zox_id(PinShape), shape, 0);
    spawn_node_input(world, node, zox_id(PinPosition), 0, b);
    const entity p1 = spawn_process(world, graph, 0), p2 = spawn_process(world, graph, 0);
    zox_tst_check(node_input_link(world, p1, node, zox_id(PinShape)) == a, "the wired input didn't read the graph's variable");
    zox_tst_check(node_input_link(world, p1, node, zox_id(PinPosition)) == b, "the input didn't read its own reference");
    zox_tst_check(!node_input(world, p1, node, zox_id(PinColor)), "a role the node hasn't was found");
    const entity own = node_variable_write(world, p1, "shape");
    zox_link(world, own, ValueLink, c);
    zox_tst_check(node_input_link(world, p1, node, zox_id(PinShape)) == c, "the process's own value wasn't read through the input");
    zox_tst_check(node_input_link(world, p2, node, zox_id(PinShape)) == a, "another process read the first one's value");
    zox_tst_check(zox_get_link(world, shape, ValueLink) == a, "the graph's variable changed");
    const entity next = spawn_node_leaf(world, prefab_node);
    new_link_single_node(world, node, next);
    spawn_node_output(world, node, zox_id(PinOut));
    wire_node_input(world, next, zox_id(PinIn), find_node_pin(world, node, zox_id(NodeOutput), zox_id(PinOut)));
    const entity d = zox_new();
    zox_link(world, node_output_write(world, p1, node, zox_id(PinOut)), ValueLink, d);
    zox_tst_check(node_input_link(world, p1, next, zox_id(PinIn)) == d, "an input wired to an output didn't read the process's value of it");
    zox_tst_check(!node_input(world, p2, next, zox_id(PinIn)), "a process that didn't write the output read something");
    // in place: next's PinShape output is its PinShape input changed (wired to node's shape input's variable), a third
    //  node reads through it, no values made; a process's own value of it is read first (a node making a new one)
    spawn_node_input(world, next, zox_id(PinShape), shape, 0);
    const entity in_place = spawn_node_output_in_place(world, next, zox_id(PinShape));
    const entity last = spawn_node_leaf(world, prefab_node);
    new_link_single_node(world, next, last);
    spawn_node_input(world, last, zox_id(PinShape), in_place, 0);
    entity values[8];
    const uint values_before = zox_get_children_by_id(world, p2, values, 8, zox_id(NodeVariable));
    zox_tst_check(node_input_link(world, p1, last, zox_id(PinShape)) == c && node_input_link(world, p2, last, zox_id(PinShape)) == a,
        "an input wired to an output in place didn't read through to its node's input");
    zox_tst_check(zox_get_children_by_id(world, p2, values, 8, zox_id(NodeVariable)) == values_before,
        "reading through an output in place made values");
    const entity e = zox_new();
    zox_link(world, node_output_write(world, p2, next, zox_id(PinShape)), ValueLink, e);
    zox_tst_check(node_input_link(world, p2, last, zox_id(PinShape)) == e, "a process's own value of an output in place wasn't read first");
    {
        zox_defer_begin();
        zox_delete(p1);
        zox_delete(p2);
        zox_delete(graph);
        zox_delete(a);
        zox_delete(b);
        zox_delete(c);
        zox_delete(d);
        zox_defer_end();
    }
}

// tst: node_insert, a node put in the chain before another: a -> b becomes a -> c -> b, c owned by a and b by c;
//  before a graph's start: graph -> d -> a
static void zox_tst_node_insert_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "tst_insert");
    const entity a = spawn_node_leaf(world, prefab_node), b = spawn_node_leaf(world, prefab_node);
    const entity c = spawn_node_leaf(world, prefab_node), d = spawn_node_leaf(world, prefab_node);
    new_link_single_node(world, graph, a);
    new_link_single_node(world, a, b);
    insert_node_before(world, c, b);
    zox_tst_check(zox_get_link(world, a, NodeLink) == c && zox_get_link(world, c, NodeLink) == b &&
        !zox_get_link_index(world, a, NodeLink, 1), "a -> b didn't become a -> c -> b");
    zox_tst_check(zox_get_parent(world, c) == a && zox_get_parent(world, b) == c, "the chain's ownership didn't follow it");
    insert_node_before(world, d, a);
    zox_tst_check(zox_get_link(world, graph, NodeLink) == d && zox_get_link(world, d, NodeLink) == a,
        "inserting before the start didn't make d the graph's start");
    {
        zox_defer_begin();
        zox_delete(graph);
        zox_defer_end();
    }
    zox_tst_check(!zox_valid(b) && !zox_valid(d), "deleting the graph left inserted nodes");
}

// tst: node_remove, a node taken out of its chain: a -> b -> c becomes a -> c, c owned by a, b gone; a start taken
//  out: the graph starts at what it linked
static void zox_tst_node_remove_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "tst_remove");
    const entity a = spawn_node_leaf(world, prefab_node), b = spawn_node_leaf(world, prefab_node);
    const entity c = spawn_node_leaf(world, prefab_node);
    new_link_single_node(world, graph, a);
    new_link_single_node(world, a, b);
    new_link_single_node(world, b, c);
    {
        zox_defer_begin();
        remove_node(world, b);
        zox_defer_end();
    }
    zox_tst_check(!zox_valid(b) && zox_valid(c), "removing b deleted [%s] c", zox_valid(c) ? "not" : "");
    zox_tst_check(zox_get_link(world, a, NodeLink) == c && zox_get_parent(world, c) == a, "a -> b -> c didn't become a -> c");
    {
        zox_defer_begin();
        remove_node(world, a);
        zox_defer_end();
    }
    zox_tst_check(zox_get_link(world, graph, NodeLink) == c && zox_get_parent(world, c) == graph,
        "removing the start didn't make the graph start at c");
    zox_delete(graph);
}

// tst: node_save, a graph saved to a file and loaded back the same: its nodes, links, pins, wires and variables
//  - a -> b, a variable "count" (5), a's output "made", b's input "in" wired to it, b's input "count" wired to the
//    variable, b's input "own" its own value (7)
//  - loaded: a new graph "tst_save", a -> b by name, the wires to the loaded output and variable, the values
static void zox_tst_node_save_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "tst_save");
    const entity a = spawn_node_leaf(world, prefab_node), b = spawn_node_leaf(world, prefab_node);
    set_ZoxName(world, a, "a");
    set_ZoxName(world, b, "b");
    new_link_single_node(world, graph, a);
    new_link_single_node(world, a, b);
    const entity count = spawn_node_variable(world, graph, "count");
    zox_setv(count, IntValue, 5);
    const entity made = spawn_node_output(world, a, zox_id(PinOut));
    spawn_node_input(world, b, zox_id(PinIn), made, 0);
    spawn_node_input(world, b, zox_id(PinCount), count, 0);
    const entity own = spawn_node_input(world, b, zox_id(PinSeed), 0, 0);
    zox_setv(own, IntValue, 7);
    const char* path = zox_tst_path("node_save.graph");
    zox_tst_check(save_nodegraph(world, graph, path), "the graph didn't save to [%s]", path);
    const entity loaded = load_nodegraph(world, 0, path);
    zox_tst_check(loaded && loaded != graph && zox_has(loaded, NodeGraph), "no graph loaded");
    if (!loaded) {
        zox_delete(graph);
        return;
    }
    const ZoxName* name = zox_get(loaded, ZoxName);
    zox_tst_check(name && !strcmp(name->value, "tst_save"), "the loaded graph isn't named tst_save");
    const entity la = zox_get_link(world, loaded, NodeLink);
    const entity lb = la ? zox_get_link(world, la, NodeLink) : 0;
    zox_tst_check(la && lb && la != a && !strcmp(zox_get(la, ZoxName)->value, "a") && !strcmp(zox_get(lb, ZoxName)->value, "b") &&
        zox_has(la, Node), "the loaded graph isn't new a -> b");
    if (lb) {
        const entity lmade = find_node_pin(world, la, zox_id(NodeOutput), zox_id(PinOut));
        const entity lcount = find_node_variable(world, loaded, "count");
        const entity lin = find_node_pin(world, lb, zox_id(NodeInput), zox_id(PinIn));
        zox_tst_check(lmade && lin && zox_get_link(world, lin, VariableLink) == lmade, "b's in isn't wired to the loaded a's made");
        zox_tst_check(lcount && zox_getv(lcount, IntValue) == 5, "the loaded count isn't 5");
        zox_tst_check(node_input(world, 0, lb, zox_id(PinCount)) == lcount, "b's count isn't wired to the loaded variable");
        const entity lown = node_input(world, 0, lb, zox_id(PinSeed));
        zox_tst_check(lown && zox_has(lown, IntValue) && zox_getv(lown, IntValue) == 7, "b's own value isn't 7");
        zox_tst_check(zox_get_parent(world, lb) == la && zox_get_parent(world, la) == loaded, "the loaded chain isn't owned");
    }
    {
        zox_defer_begin();
        zox_delete(graph);
        zox_delete(loaded);
        zox_defer_end();
    }
}
