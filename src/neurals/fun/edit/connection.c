// Immediate edges into a packed cluster do not change the execution order,
// the delayed snapshot, or any other owner's offsets. Stage only its arrays.
static int neural_edit_local(ecs* world, entity brain, neural_edit action) {
    const byte add = action.kind == neural_add_connection;
    if (!add && action.kind != neural_remove_connection) {
        return -1;
    }
    if (add && (action.connection.source & neural_delayed_bit)) {
        return -1;
    }
    const NeuralIdentities* ids = zox_get(brain, NeuralIdentities);
    const int destination = neural_find_slot(ids, action.destination);
    if (destination < 0) {
        return 0;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    entity cluster = 0;
    const NeuralNeurons* neurons = NULL;
    int row = 0;
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const NeuralNeurons* packed = zox_get(e, NeuralNeurons);
        if (packed) {
            const int first = neural_child_slot(world, e, 1);
            if (destination >= first && destination - first < packed->length) {
                cluster = e;
                neurons = packed;
                row = destination - first;
                break;
            }
        }
    }
    if (!cluster) {
        return -1;
    }
    const NeuralConnections* old = zox_get(cluster, NeuralConnections);
    const NeuralTraces* old_traces = zox_get(cluster, NeuralTraces);
    const int first = row ? neurons->value[row - 1] : 0;
    const int end = neurons->value[row];
    int edge = end;
    int change = 1;
    if (add) {
        const int source = neural_find_slot(ids, action.connection.source);
        if (source < 0 || source >= destination || !isfinite(action.connection.weight)) {
            return 0;
        }
        action.connection.source = source;
        for (int i = first; i < end; i++) {
            if (old->sources[i] == (uint) source) {
                return 0;
            }
        }
    } else {
        if (action.ordinal >= (uint) (end - first)) {
            return 0;
        }
        edge = first + action.ordinal;
        if (old->sources[edge] & neural_delayed_bit) {
            return -1;
        }
        change = -1;
    }
    const int old_count = old_traces ? old_traces->length : 0;
    int trace = 0;
    while (trace < old_count && old_traces->value[trace].edge < edge) {
        trace++;
    }
    const byte drop = !add && trace < old_count && old_traces->value[trace].edge == edge;
    const byte insert = add && action.plastic;
    const int trace_count = old_count + insert - drop;
    const int gradient_count = insert && !zox_has(brain, NeuralGradients) ? ids->length : 0;
    NeuralConnections edges = { 0 };
    NeuralNeurons ranges = { 0 };
    NeuralTraces traces = { 0 };
    NeuralGradients gradients = { 0 };
    initialize_NeuralConnections(&edges, old->length + change);
    initialize_NeuralNeurons(&ranges, neurons->length);
    initialize_NeuralTraces(&traces, trace_count);
    initialize_NeuralGradients(&gradients, gradient_count);
    if (edges.length != old->length + change || ranges.length != neurons->length ||
        traces.length != trace_count || gradients.length != gradient_count) {
        dispose_NeuralConnections(&edges);
        dispose_NeuralNeurons(&ranges);
        dispose_NeuralTraces(&traces);
        dispose_NeuralGradients(&gradients);
        return 0;
    }
    for (int i = 0; i < neurons->length; i++) {
        ranges.value[i] = neurons->value[i] + (i >= row ? change : 0);
    }
    int next = 0;
    for (int i = 0; i < edges.length; i++) {
        if (add && i == edge) {
            neural_initialize_edge(&edges, i, action.connection);
        } else {
            next += !add && next == edge;
            neural_initialize_edge(&edges, i, neural_connection_at(old, next++));
        }
    }
    for (int i = 0, j = 0; i < trace_count; i++) {
        if (insert && i == trace) {
            traces.value[i] = (neural_trace) { edge, 0 };
        } else {
            j += drop && j == trace;
            traces.value[i] = old_traces->value[j++];
            if (traces.value[i].edge >= edge) {
                traces.value[i].edge += change;
            }
        }
    }
    NeuralConnections* live_edges = zox_getm(cluster, NeuralConnections);
    NeuralNeurons* live_ranges = zox_getm(cluster, NeuralNeurons);
    dispose_NeuralConnections(live_edges);
    *live_edges = edges;
    dispose_NeuralNeurons(live_ranges);
    *live_ranges = ranges;
    if (trace_count) {
        zox_add(cluster, NeuralTraces);
        NeuralTraces* live = zox_getm(cluster, NeuralTraces);
        dispose_NeuralTraces(live);
        live->value = traces.value;
        live->length = traces.length;
    } else if (drop) {
        zox_remove(cluster, NeuralTraces);
        byte any = zox_has(brain, NeuralTraces);
        for (int i = 0; i < children.length && !any; i++) {
            any = zox_has(children.value[i], NeuralTraces);
        }
        if (!any) {
            zox_remove(brain, NeuralGradients);
        }
    }
    if (gradient_count) {
        zox_add(brain, NeuralGradients);
        NeuralGradients* live = zox_getm(brain, NeuralGradients);
        live->value = gradients.value;
        live->length = gradients.length;
    }
    return 1;
}
