// a create shape node: a box from its "position" and "size" inputs (their own values, or graph variables a run may have
//  its own of), out of its "shape" output: the run's own box (ModelRun shapes), for fill nodes wired to it
static byte3 model_shape_input(const StackRun* s, entity role) {
    const byte3* value = stack_input(s, role, zox_id(Byte3Value));
    return value ? *value : byte3_zero;
}

void model_shape_step(ecs* world, ModelRun* run, const StackRun* s) {
    const entity output = find_node_pin(world, s->step->node, zox_id(NodeOutput), zox_id(PinShape));
    if (!output || run->shapes_count == model_run_shapes_max) {
        return;
    }
    run->shapes[run->shapes_count++] = (ModelRunShape) { output, model_shape_input(s, zox_id(PinPosition)),
        model_shape_input(s, zox_id(PinSize)) };
}
