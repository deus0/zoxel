// a model's run (ModelRun, sys/stack.c): its own values by name, its own boxes of create shape nodes, its size
#define model_run_has_range 1
#define model_run_has_dark 2

// a palette node's range and dark (sys/block.c), for the nodes after
static inline void model_run_range(ModelRun* run, byte2 range) {
    run->range = range;
    run->palette |= model_run_has_range;
}

static inline void model_run_dark(ModelRun* run, byte dark) {
    run->dark = dark;
    run->palette |= model_run_has_dark;
}

// run's own value name, NULL if it has none
StackData* model_run_value(const ModelRun* run, const char* name) {
    for (byte i = 0; i < run->count; i++) {
        if (!strcmp(run->values[i].name, name)) {
            return (StackData*) &run->values[i].value;
        }
    }
    return NULL;
}

// run's own value name set (a literal's name, kept): in place of its graph's variable for the nodes after
void model_run_set(ModelRun* run, const char* name, StackData value) {
    StackData* own = model_run_value(run, name);
    if (own) {
        *own = value;
    } else if (run->count < model_run_values_max) {
        run->values[run->count++] = (StackValue) { name, value };
    }
}

// its size node's box (its own "size", else its graph's): nodes scale their shapes to it, zero unscaled
byte3 model_run_size(ecs* world, const ModelRun* run) {
    const StackData* own = model_run_value(run, "size");
    if (own) {
        return own->b3;
    }
    const entity size = find_node_variable(world, run->graph, "size");
    return size && zox_has(size, Byte3Value) ? zox_getv(size, Byte3Value) : byte3_zero;
}

// the boxes of a step's shape input role visited (none: only whether it has one): a create shape node's box (the run's
//  own), or its shape's (ValueLink); 0 if it has none
byte model_input_boxes(const ModelRun* run, const StackRun* s, entity role, shape3_box_visitor visit, void* data) {
    ecs* world = s->world;
    const entity source = stack_input_source(s, role);
    for (byte i = 0; source && i < run->shapes_count; i++) {
        if (run->shapes[i].pin == source) {
            if (visit) {
                visit(run->shapes[i].position, run->shapes[i].size, data);
            }
            return 1;
        }
    }
    const entity shape = source ? zox_get_link(s->world, source, ValueLink) : 0;
    if (!zox_valid(shape)) {
        return 0;
    }
    if (visit) {
        shape3_visit_boxes(s->world, shape, visit, data);
    }
    return 1;
}

// the box of a step's "shape" input (its bounds, a union's all of them), scaled to the run's size as a paint's or
//  sprinkle's: 0 if it has none
byte model_node_box(ecs* world, const ModelRun* run, const StackRun* s, byte3* position, byte3* size) {
    const entity source = stack_input_source(s, zox_id(PinShape));
    byte found = 0;
    for (byte i = 0; source && i < run->shapes_count && !found; i++) {
        if (run->shapes[i].pin == source) {
            *position = run->shapes[i].position;
            *size = run->shapes[i].size;
            found = 1;
        }
    }
    if (!found) {
        const entity shape = source ? zox_get_link(world, source, ValueLink) : 0;
        if (!zox_valid(shape)) {
            return 0;
        }
        const Shape3Bounds bounds = shape3_bounds(world, shape);
        if (bounds.upper.x < bounds.lower.x) {
            return 0;
        }
        *position = (byte3) { bounds.lower.x, bounds.lower.y, bounds.lower.z };
        *size = (byte3) { bounds.upper.x - bounds.lower.x, bounds.upper.y - bounds.lower.y, bounds.upper.z - bounds.lower.z };
    }
    const byte3 scale = model_run_size(world, run);
    if (!byte3_equals(scale, byte3_zero)) {
        scale_node_transform(scale, position, size);
    }
    return 1;
}
