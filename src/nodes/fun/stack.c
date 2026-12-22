// a stacked graph (NodeGraphStacked) runs all at once: its nodes in order (GraphStack), each input's source found once,
//  and its place among its graph's variables when it's one (decided 2026-12-22: no names in a run's reads)
//  - a run's own values (a texture's fill, an item graph's model) by those places (StackSlot), set by a variable's
//    entity or once by its name (stack_slots_named: a variable's name its interface, as a parameter's)
//  - else its holder's own variables (a model's: node_variable_own) by their VariableLink, else its graph's
//  - no process (textures/sys/stack.c)
typedef union {
    color c;
    byte b;
    int i;
    float f;
    byte3 b3;
    entity e;               // a reference (an item graph's model, texture or item)
} StackData;

typedef struct {
    const char* name;
    StackData value;
} StackValue;               // a run's own value of its graph's variable name, its caller's (stack_slots_named)

typedef struct {
    StackData value;
    byte set;
} StackSlot;                // a run's own value of a graph variable, at the variable's place (GraphStack variables)

typedef struct {
    ecs* world;
    const StackStep* step;
    const StackSlot* values;    // by its stack's variables' places, count of them (0: none of its own)
    int count;
    entity own;             // its holder (a model): its own variables (node_variable_own) in place of its graph's
    const GraphStack* stack;    // its steps' (an off chain target compiled by it: node_repeat_target)
} StackRun;

// variable's place in stack's variables, one on: 0 if it isn't one (or there's no stack)
static byte graph_stack_variable(const GraphStack* stack, entity variable) {
    for (byte i = 0; stack && i < stack->variables_count; i++) {
        if (stack->variables[i] == variable) {
            return i + 1;
        }
    }
    return 0;
}

static void graph_stack_step(ecs* world, const GraphStack* stack, entity node, StackStep* step) {
    entity pins[node_variables_max];
    const uint count = zox_get_children_by_id(world, node, pins, node_variables_max, zox_id(NodeInput));
    *step = (StackStep) { .node = node };
    for (uint i = 0; i < count && step->count < node_step_inputs; i++) {
        // an output with no value of its own (a model's create shape node's) the output: its run keeps its value
        const entity found = node_input_pin(world, 0, pins[i]);
        const entity source = found ? found : zox_get_link(world, pins[i], VariableLink);
        step->inputs[step->count++] = (StackInput) { pins[i], source, graph_stack_variable(stack, source) };
    }
}

// graph's stack, compiled if it has none (its first run, after an edit: node_graph_edited) or is another's (copied)
const GraphStack* graph_stack(ecs* world, entity graph) {
    GraphStack* stack = zox_getm(graph, GraphStack);
    if (!stack->count || stack->graph != graph) {
        stack->graph = graph;
        stack->count = 0;
        stack->variables_count = zox_get_children_by_id(world, graph, stack->variables, node_stack_variables,
            zox_id(NodeVariable));
        for (entity node = zox_get_link(world, graph, NodeLink); zox_valid(node); node = zox_get_link(world, node, NodeLink)) {
            if (stack->count == node_stack_max) {
                zox_loge("[graph_stack] [%s] has over [%i] nodes", zox_getn(graph), node_stack_max);
                break;
            }
            graph_stack_step(world, stack, node, &stack->steps[stack->count++]);
        }
    }
    return stack;
}

// slots (count: stack's variables_count) set to values by their variables' names, the rest unset: a name found once
//  as it's set, not as it's read; its count
int stack_slots_named(ecs* world, const GraphStack* stack, StackSlot* slots, const StackValue* values, int count) {
    memset(slots, 0, stack->variables_count * sizeof(StackSlot));
    for (int i = 0; i < count; i++) {
        byte place = 0;
        for (byte j = 0; j < stack->variables_count && !place; j++) {
            const ZoxName* name = zox_get(stack->variables[j], ZoxName);
            place = name && !strcmp(name->value, values[i].name) ? j + 1 : 0;
        }
        if (place) {
            slots[place - 1] = (StackSlot) { values[i].value, 1 };
        }
    }
    return stack->variables_count;
}

// slots' value of variable (one of stack's) set: 0 if it isn't one of its
byte stack_slot_set(const GraphStack* stack, StackSlot* slots, entity variable, StackData value) {
    const byte place = graph_stack_variable(stack, variable);
    if (place) {
        slots[place - 1] = (StackSlot) { value, 1 };
    }
    return place;
}

// run's step's input role, NULL if it has none
static const StackInput* stack_input_find(const StackRun* run, entity role) {
    ecs* world = run->world;
    for (byte i = 0; i < run->step->count; i++) {
        if (zox_has_id(run->step->inputs[i].pin, role)) {
            return &run->step->inputs[i];
        }
    }
    return NULL;
}

// the source of run's step's input role, 0 if it has none
entity stack_input_source(const StackRun* run, entity role) {
    const StackInput* input = stack_input_find(run, role);
    return input ? input->source : 0;
}

// run's own value of input (its slot, set), NULL if it has none
static const StackData* stack_input_slot(const StackRun* run, const StackInput* input) {
    const byte place = input->variable;
    return place && place <= run->count && run->values[place - 1].set ? &run->values[place - 1].value : NULL;
}

// run's holder's own variable of input's (by its VariableLink), 0 if none
static entity stack_input_own(const StackRun* run, const StackInput* input) {
    return input->variable && run->own ? find_process_value(run->world, run->own, input->source) : 0;
}

// the value run's step's input role reads (of type: ColorValue): the run's own (its variable's place), its holder's
//  own, else its source's; NULL if it has none, an error if its source is another type (a variable of the wrong type
//  wired to it)
const void* stack_input(const StackRun* run, entity role, entity type) {
    ecs* world = run->world;
    const StackInput* input = stack_input_find(run, role);
    if (!input || !input->source) {
        return NULL;
    }
    if (!zox_has_id(input->source, type)) {
        zox_loge("[stack_input] [%s]'s input [%s] isn't a [%s]", zox_getn(run->step->node), zox_get_name(role),
            zox_get_name(type));
        return NULL;
    }
    const StackData* slot = stack_input_slot(run, input);
    if (slot) {
        return slot;
    }
    const entity own = stack_input_own(run, input);
    return own && zox_has_id(own, type) ? zox_get_id(own, type) : zox_get_id(input->source, type);
}

// the entity run's step's input role references (ValueLink: a shape), 0 if none: the run's own (.e), its holder's
//  own, else its source's, as stack_input
entity stack_input_link(const StackRun* run, entity role) {
    ecs* world = run->world;
    const StackInput* input = stack_input_find(run, role);
    if (!input || !input->source) {
        return 0;
    }
    const StackData* slot = stack_input_slot(run, input);
    if (slot) {
        return slot->e;
    }
    const entity own = stack_input_own(run, input);
    const entity link = own ? zox_get_link(world, own, ValueLink) : 0;
    return link ? link : zox_get_link(world, input->source, ValueLink);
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
