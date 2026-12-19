// a stacked graph (NodeGraphStacked) runs all at once: its nodes in order (GraphStack), each input's source found once,
//  a run reading them with its own values by name (a texture's fill), or its holder's own variables (a model's:
//  node_variable_own), in place of its graph's variables; no process (textures/sys/stack.c)
typedef union {
    color c;
    byte b;
    int i;
    float f;
    byte3 b3;
} StackData;

typedef struct {
    const char* name;
    StackData value;
} StackValue;

typedef struct {
    ecs* world;
    const StackStep* step;
    const StackValue* values;
    int count;
    entity own;             // its holder (a model): its own variables (node_variable_own) in place of its graph's
} StackRun;

static void graph_stack_step(ecs* world, entity node, StackStep* step) {
    entity pins[node_variables_max];
    const uint count = zox_get_children_by_id(world, node, pins, node_variables_max, zox_id(NodeInput));
    *step = (StackStep) { .node = node };
    for (uint i = 0; i < count && step->count < node_step_inputs; i++) {
        // an output with no value of its own (a model's create shape node's) the output: its run keeps its value
        const entity source = node_input_pin(world, 0, pins[i]);
        step->inputs[step->count++] = (StackInput) { pins[i], source ? source : zox_get_link(world, pins[i], VariableLink) };
    }
}

// graph's stack, compiled if it has none (its first run, after an edit: node_graph_edited) or is another's (copied)
const GraphStack* graph_stack(ecs* world, entity graph) {
    GraphStack* stack = zox_getm(graph, GraphStack);
    if (!stack->count || stack->graph != graph) {
        stack->graph = graph;
        stack->count = 0;
        for (entity node = zox_get_link(world, graph, NodeLink); zox_valid(node); node = zox_get_link(world, node, NodeLink)) {
            if (stack->count == node_stack_max) {
                zox_loge("[graph_stack] [%s] has over [%i] nodes", zox_getn(graph), node_stack_max);
                break;
            }
            graph_stack_step(world, node, &stack->steps[stack->count++]);
        }
    }
    return stack;
}

// the source of run's step's input role, 0 if it has none
entity stack_input_source(const StackRun* run, entity role) {
    ecs* world = run->world;
    for (byte i = 0; i < run->step->count; i++) {
        if (zox_has_id(run->step->inputs[i].pin, role)) {
            return run->step->inputs[i].source;
        }
    }
    return 0;
}

// the value run's step's input role reads (of type: ColorValue): the run's own by its variable's name, else its source's;
//  NULL if it has none, an error if its source is another type (a variable of the wrong type wired to it)
const void* stack_input(const StackRun* run, entity role, entity type) {
    ecs* world = run->world;
    const entity source = stack_input_source(run, role);
    if (!source) {
        return NULL;
    }
    if (!zox_has_id(source, type)) {
        zox_loge("[stack_input] [%s]'s input [%s] isn't a [%s]", zox_getn(run->step->node), zox_get_name(role),
            zox_get_name(type));
        return NULL;
    }
    const ZoxName* name = zox_has(source, NodeVariable) ? zox_get(source, ZoxName) : NULL;
    for (int i = 0; name && i < run->count; i++) {
        if (!strcmp(name->value, run->values[i].name)) {
            return &run->values[i].value;
        }
    }
    const entity own = name && run->own ? find_node_variable(world, run->own, name->value) : 0;
    return own && zox_has_id(own, type) ? zox_get_id(own, type) : zox_get_id(source, type);
}

// the entity run's step's input role references (ValueLink: a shape), 0 if none
entity stack_input_link(const StackRun* run, entity role) {
    const entity source = stack_input_source(run, role);
    return source ? zox_get_link(run->world, source, ValueLink) : 0;
}

// a stack system past its budget (seconds) this frame, by its own clock (frame, began): the rest go on next frame
byte stack_budget_over(double budget, double* frame, double* began) {
    const double now = current_time_in_seconds();
    if (*frame != zox_current_time) {
        *frame = zox_current_time;
        *began = now;
    }
    return now - *began > budget;
}
