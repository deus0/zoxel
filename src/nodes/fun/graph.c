// A nodegraph: a root for its nodes and variables, so a graph has many starts and named variables
//  - starts: new_link_single_node(world, graph, node), each a way in (spawn_process picks one)
//  - variables: v = spawn_node_variable(world, graph, "size"), then zox_setv(v, Int3Value, ...), its default
//      (into a local: zox_setv uses its entity more than once, a call in it spawns more than one)
//  - a running process reads node_variable (its own value, else the graph's default) and writes
//      node_variable_write (its own value): a graph is shared and never written while running
#define node_variables_max 64

entity spawn_nodegraph(ecs* world, entity parent, const char* name) {
    zox_instance(prefab_nodegraph);
    zox_name(name);
    set_ZoxName(world, e, name);    // its name as given (a spawned name gets a number), as the editor shows it
    if (parent) {
        zox_set_parent_non_fragment(world, e, parent);
    }
    return e;
}

// a process walking graph from start, or its first start (a process linked to a graph by NodeLink also begins at
//  its first start: node_start_system)
entity spawn_process(ecs* world, entity graph, entity start) {
    const entity first = start ? start : zox_get_link(world, graph, NodeLink);
    if (!zox_valid(first)) {
        zox_loge("[spawn_process] graph [%s] has no start", zox_getn(graph));
        return 0;
    }
    zox_instance(prefab_process);
    zox_name("process");
    zox_link(world, e, NodeGraphLink, graph);
    zox_link(world, e, NodeLink, first);
    return e;
}

// a variable of parent (a graph's default, or a process's own): set its value component after
entity spawn_node_variable(ecs* world, entity parent, const char* name) {
    const entity e = zox_new();
    zox_add(e, NodeVariable);
    set_ZoxName(world, e, name);
    zox_set_parent_non_fragment(world, e, parent);
    return e;
}

// parent's child with tag named name (ZoxName), 0 if none
entity find_named_child(ecs* world, entity parent, entity tag, const char* name) {
    if (!zox_valid(parent)) {
        return 0;
    }
    iter it = zox_children(world, parent);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity child = it.entities[i];
            const ZoxName* child_name = zox_has_id(child, tag) ? zox_get(child, ZoxName) : NULL;
            if (child_name && !strcmp(child_name->value, name)) {
                zox_children_end(it);
                return child;
            }
        }
    }
    return 0;
}

// parent's variable named name, 0 if none
entity find_node_variable(ecs* world, entity parent, const char* name) {
    return find_named_child(world, parent, zox_id(NodeVariable), name);
}

// a process's variable to read: its own value if it set one, else its graph's default, 0 if neither has it
entity node_variable(ecs* world, entity process, const char* name) {
    const entity own = find_node_variable(world, process, name);
    return own ? own : find_node_variable(world, zox_get_link(world, process, NodeGraphLink), name);
}

// holder's own variable name, made the first time (its child, deleted with it, linked to graph's if it's found): a
//  process's, or a stacked graph's run's holder's (a model's, models' fun/run.c)
//  - made in a system (deferred) it's found from the next merge: write a variable once per node
entity node_variable_own(ecs* world, entity holder, entity graph, const char* name) {
    const entity own = find_node_variable(world, holder, name);
    if (own) {
        return own;
    }
    const entity e = spawn_node_variable(world, holder, name);
    const entity variable = find_node_variable(world, graph, name);
    if (variable) {
        zox_link(world, e, VariableLink, variable);
    }
    return e;
}

// a process's own variable to write, made the first time (node_variable_own): zox_setv its value after
//  - only a process: 0 for a graph, a run never writes its graph
entity node_variable_write(ecs* world, entity process, const char* name) {
    if (!zox_valid(process) || !zox_has(process, NodeRun)) {
        zox_loge("[node_variable_write] [%s] isn't a process: graphs aren't written while running", zox_getn(process));
        return 0;
    }
    const entity graph = zox_get_link(world, process, NodeGraphLink);
    if (!find_node_variable(world, graph, name)) {
        zox_logw("[node_variable_write] [%s]'s graph has no variable [%s]", zox_getn(process), name);
    }
    return node_variable_own(world, process, graph, name);
}

// a process's own value of its graph's variable name, set to value (of type: a value component, ColorValue), only
//  where it differs from the graph's: the same, no entity (the process reads the graph's: fewer per run); 0 then, or
//  if its graph hasn't the variable; an error if the graph's is another type
entity node_variable_override(ecs* world, entity process, const char* name, entity type, const void* value, size_t size) {
    const entity graph = zox_get_link(world, process, NodeGraphLink);
    const entity variable = find_node_variable(world, graph, name);
    if (!variable) {
        return 0;
    }
    if (!zox_has_id(variable, type)) {
        zox_loge("[node_variable_override] [%s]'s variable [%s] isn't a [%s]", zox_getn(graph), name, zox_get_name(type));
        return 0;
    }
    if (!memcmp(zox_get_id(variable, type), value, size)) {
        return 0;
    }
    const entity e = node_variable_write(world, process, name);
    zox_set_id_bytes(e, type, size, value);
    return e;
}

// Pins: a node's inputs and outputs, children tagged by their role (PinShape, PinColor: nodes' common ones, a
//  module its own), found by that tag; ZoxName its role's name for the editor (its tag's, "Pin" left out)
//  - an input is wired (VariableLink) to a graph variable or to another node's output, or holds its own value (a
//    value component, or ValueLink to an entity: a shape)
//  - an output holds nothing: a process writes its own value of it (node_output_write), the inputs wired to it read that
//  - node_input: the entity to read for a process, node_input_link: the entity it references
static entity spawn_node_pin(ecs* world, entity node, entity kind, entity role) {
    const entity e = zox_new();
    zox_add_id(e, kind);
    zox_add_id(e, role);
    const char* name = zox_get_name(role);
    set_ZoxName(world, e, name && !strncmp(name, "Pin", 3) ? name + 3 : "?");
    zox_set_parent_non_fragment(world, e, node);
    return e;
}

// node's pin of kind (NodeInput, NodeOutput) and role (PinShape), 0 if none
entity find_node_pin(ecs* world, entity node, entity kind, entity role) {
    entity pins[node_variables_max];
    const uint count = zox_get_children_by_id(world, node, pins, node_variables_max, role);
    for (uint i = 0; i < count; i++) {
        if (zox_has_id(pins[i], kind)) {
            return pins[i];
        }
    }
    return 0;
}

entity spawn_node_input(ecs* world, entity node, entity role, entity variable, entity value) {
    const entity e = spawn_node_pin(world, node, zox_id(NodeInput), role);
    if (variable) {
        zox_link(world, e, VariableLink, variable);
    }
    if (value) {
        zox_link(world, e, ValueLink, value);
    }
    return e;
}

// an input of a generic role (PinA) named by its meaning ("voxel"), the editor's label for it
entity spawn_node_input_named(ecs* world, entity node, entity role, const char* name, entity variable, entity value) {
    const entity e = spawn_node_input(world, node, role, variable, value);
    set_ZoxName(world, e, name);
    return e;
}

entity spawn_node_output(ecs* world, entity node, entity role) {
    return spawn_node_pin(world, node, zox_id(NodeOutput), role);
}

// node's output role, its input role changed in place (InPlaceLink): no value per process, read through to the input
entity spawn_node_output_in_place(ecs* world, entity node, entity role) {
    const entity e = spawn_node_output(world, node, role);
    const entity input = find_node_pin(world, node, zox_id(NodeInput), role);
    if (input) {
        zox_link(world, e, InPlaceLink, input);
    } else {
        zox_loge("[spawn_node_output_in_place] [%s] has no input [%s]", zox_getn(node), zox_get_name(role));
    }
    return e;
}

// wires node's input role to source (a graph variable or a node's output), the input made if it has none
void wire_node_input(ecs* world, entity node, entity role, entity source) {
    node_graph_edited(world, node);
    const entity input = find_node_pin(world, node, zox_id(NodeInput), role);
    if (input) {
        zox_link(world, input, VariableLink, source);
    } else {
        spawn_node_input(world, node, role, source, 0);
    }
}

// a process's own value of source (a graph variable or a node's output), 0 if it has none
entity find_process_value(ecs* world, entity process, entity source) {
    entity values[node_variables_max];
    const uint count = zox_get_children_by_id(world, process, values, node_variables_max, zox_id(NodeVariable));
    for (uint i = 0; i < count; i++) {
        if (zox_get_link(world, values[i], VariableLink) == source) {
            return values[i];
        }
    }
    return 0;
}

// the entity holding node's input role for process: its own value of what the input's wired to, else the graph's
//  variable (an output has no default: 0), or the input itself (its own value); 0 if the node has no such input
//  - an output in place (InPlaceLink) with no value of the process's own: what its node's input reads (a chain of
//    nodes drawing on one texture makes no values, a node making a new one writes its own)
static entity node_input_pin(ecs* world, entity process, entity input) {
    const entity source = input ? zox_get_link(world, input, VariableLink) : 0;
    if (!source) {
        return input;
    }
    if (zox_has(source, NodeOutput)) {
        const entity own = process ? find_process_value(world, process, source) : 0;    // an output has no default
        const entity through = zox_get_link(world, source, InPlaceLink);
        return own || !through ? own : node_input_pin(world, process, through);
    }
    // its own: linked to the variable, or by its name (written before it began, its graph not linked yet)
    entity own = process ? find_process_value(world, process, source) : 0;
    const ZoxName* name = zox_get(source, ZoxName);
    if (!own && process && name) {
        own = find_node_variable(world, process, name->value);
    }
    return own ? own : source;
}

entity node_input(ecs* world, entity process, entity node, entity role) {
    return node_input_pin(world, process, find_node_pin(world, node, zox_id(NodeInput), role));
}

// node_input holding a value of type (a value component: ByteValue, ColorValue): 0 if it has no such input, an error
//  if it holds another type (a variable of the wrong type wired to it)
entity node_input_typed(ecs* world, entity process, entity node, entity role, entity type) {
    const entity source = node_input(world, process, node, role);
    if (!source || zox_has_id(source, type)) {
        return source;
    }
    zox_loge("[node_input_typed] [%s]'s input [%s] isn't a [%s]", zox_getn(node), zox_get_name(role), zox_get_name(type));
    return 0;
}

// the entity node's input role references for process (ValueLink: a shape), 0 if none
entity node_input_link(ecs* world, entity process, entity node, entity role) {
    const entity source = node_input(world, process, node, role);
    return source ? zox_get_link(world, source, ValueLink) : 0;
}

// a process's own value of node's output role to write, made the first time; 0 if the node has no such output
entity node_output_write(ecs* world, entity process, entity node, entity role) {
    const entity output = find_node_pin(world, node, zox_id(NodeOutput), role);
    if (!output) {
        zox_loge("[node_output_write] [%s] has no output [%s]", zox_getn(node), zox_get_name(role));
        return 0;
    }
    const entity own = find_process_value(world, process, output);
    if (own) {
        return own;
    }
    const entity e = spawn_node_variable(world, process, zox_get(output, ZoxName)->value);
    zox_link(world, e, VariableLink, output);
    return e;
}

// puts node in the execution chain just before before: its parent (the node or graph linking it: chains are built with
//  new_link_single_node) links node instead, node links before; node becomes before's parent
void insert_node_before(ecs* world, entity node, entity before) {
    const entity previous = zox_get_parent(world, before);
    if (!zox_valid(previous) || !(zox_has(previous, Node) || zox_has(previous, NodeGraph)) || node == before) {
        zox_loge("[insert_node_before] [%s] isn't in a chain", zox_getn(before));
        return;
    }
    zox_unlink(world, previous, NodeLink, before);
    new_link_single_node(world, previous, node);
    new_link_single_node(world, node, before);
}

// node kinds a graph editor can create, each module registering its own (models: "shape3")
#define node_kinds_max 32
typedef entity (*node_kind_spawn)(ecs* world);
typedef struct {
    const char* name;
    node_kind_spawn spawn;
    entity graph_type;
} NodeKind;
NodeKind node_kinds[node_kinds_max];
byte node_kinds_count = 0;

void add_graph_node_kind(const char* name, entity graph_type, node_kind_spawn spawn) {
    if (node_kinds_count < node_kinds_max) {
        node_kinds[node_kinds_count++] = (NodeKind) { name, spawn, graph_type };
    } else {
        zox_loge("[add_graph_node_kind] no room for [%s], over [%i] kinds", name, node_kinds_max);
    }
}

void add_node_kind(const char* name, node_kind_spawn spawn) {
    add_graph_node_kind(name, 0, spawn);
}

// a graph's preview for an editor: a module's (add_node_preview) that can run graph (models: its model graphs,
//  textures: its texture graphs) returns what it runs on under holder (from seed), tagged StackSnapshots: its
//  NodeSnapshot children each node's step as it finishes; 0 from all: none for this graph
typedef entity (*node_preview_spawner)(ecs* world, entity graph, entity holder, lint seed);
#define node_previews_max 4
node_preview_spawner node_previews[node_previews_max];
byte node_previews_count = 0;

void add_node_preview(node_preview_spawner spawn) {
    if (node_previews_count < node_previews_max) {
        node_previews[node_previews_count++] = spawn;
    }
}

entity node_preview_spawn(ecs* world, entity graph, entity holder, lint seed) {
    entity preview = 0;
    for (byte i = 0; i < node_previews_count && !preview; i++) {
        preview = node_previews[i](world, graph, holder, seed);
    }
    return preview;
}

// a new empty graph for an editor (New > Graph): a module that runs graphs sets it (models: a model graph), else a bare one
entity (*node_graph_spawn_new)(ecs* world, const char* name) = 0;

// the snapshot of node in preview, 0 if none (yet)
entity find_node_snapshot(ecs* world, entity preview, entity node) {
    if (zox_valid(preview)) {
        iter children = zox_children(world, preview);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                const entity snapshot = children.entities[i];
                if (zox_has(snapshot, NodeSnapshot) && zox_get_link(world, snapshot, SnapshotOfLink) == node) {
                    zox_children_end(children);
                    return snapshot;
                }
            }
        }
    }
    return 0;
}

// takes node out of its execution chain and deletes it: the node or graph before it links what it linked (and owns
//  them), the inputs wired to its outputs are unwired with it
void remove_node(ecs* world, entity node) {
    node_graph_edited(world, node);
    const entity previous = zox_get_parent(world, node);
    if (zox_valid(previous) && (zox_has(previous, Node) || zox_has(previous, NodeGraph))) {
        zox_unlink(world, previous, NodeLink, node);
        entity nexts[16];
        int count = 0;
        for (entity next; count < 16 && (next = zox_get_link_index(world, node, NodeLink, count)); count++) {
            nexts[count] = next;
        }
        for (int i = 0; i < count; i++) {
            new_link_single_node(world, previous, nexts[i]);
        }
    }
    zox_delete(node);
}

// Content owners attach the copied data after Nodes establishes snapshot identity and lifetime.
entity spawn_node_snapshot(ecs* world, entity target, entity node) {
    const entity snapshot = zox_new();
    zox_add(snapshot, NodeSnapshot);
    const entity original = zox_get_link(world, node, NodePreviewOriginalLink);
    zox_link(world, snapshot, SnapshotOfLink, original ? original : node);
    zox_set_parent_non_fragment(world, snapshot, target);
    return snapshot;
}

// Resolve snapshots in execution order independently of ECS child order.
byte node_snapshots_in_order(ecs* world, entity graph, entity target, entity* snapshots, int* count) {
    const GraphStack* stack = zox_get(graph, GraphStack);
    if (!stack || !stack->count) {
        return 0;
    }
    *count = stack->count;
    memset(snapshots, 0, *count * sizeof(*snapshots));
    iter children = zox_children(world, target);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity snapshot = children.entities[i];
            if (!zox_has(snapshot, NodeSnapshot)) {
                continue;
            }
            const entity node = zox_get_link(world, snapshot, SnapshotOfLink);
            int step = 0;
            while (step < *count && stack->steps[step].node != node) {
                step++;
            }
            if (step == *count || snapshots[step]) {
                zox_children_end(children);
                return 0;
            }
            snapshots[step] = snapshot;
        }
    }
    for (int step = 0; step < *count; step++) {
        if (!snapshots[step]) {
            return 0;
        }
    }
    return 1;
}
