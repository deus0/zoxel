// Export the current graph for Graphviz. The caller supplies and owns the stream.
void write_neural_graph(ecs* world, entity brain, FILE* stream) {
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    if (!signals) {
        return;
    }
    const NeuralConnections* edges = zox_get(brain, NeuralConnections);
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const ordered_children children = zox_get_ordered_children(world, brain);
    fprintf(stream, "digraph brain {\n");
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const NeuronId* id = zox_get(e, NeuronId);
        if (!id) {
            continue;
        }
        const NeuralNeurons* neurons = zox_get(e, NeuralNeurons);
        const NeuralConnections* cluster_edges = zox_get(e, NeuralConnections);
        const NeuralIncoming* incoming = zox_get(e, NeuralIncoming);
        const int count = neurons ? neurons->length : 1;
        const int2 range = incoming ? incoming->value : (int2) { 0, 0 };
        if (neurons) {
            fprintf(stream, "  subgraph cluster_%u {\n", id->value);
        }
        for (int j = 0; j < count; j++) {
            const uint node = id->value + j;
            fprintf(stream, "  n%u [label=\"%u: %g\"];\n", node, node, signals->value[node]);
        }
        if (neurons) {
            fprintf(stream, "  }\n");
        }
        int first = range.x;
        for (int j = 0; j < count; j++) {
            const int end = neurons ? neurons->value[j] : range.y;
            const neural_connection* links = neurons ? cluster_edges->value : edges->value;
            for (; first < end; first++) {
                const uint source = links[first].source;
                const byte delayed = (source & neural_delayed_bit) != 0;
                const uint neuron = delayed ? previous->value[source & ~neural_delayed_bit].neuron : source;
                fprintf(stream, "  n%u -> n%u [label=\"%g\"%s];\n",
                    neuron, id->value + j, links[first].weight, delayed ? ", style=dashed" : "");
            }
        }
    }
    const NeuralModulators* mods = zox_get(brain, NeuralModulators);
    if (mods) {
        const char* labels[] = { "sensitivity", "threshold", "learning rate", "persistence", "excitation", "activity", "attention" };
        for (int i = 0; i < mods->length; i++) {
            const neural_modulator mod = mods->value[i];
            fprintf(stream, "  n%u -> n%u [label=\"%s%s: %g\", style=dotted];\n",
                previous->value[mod.source].neuron, mod.target / 2, mod.target % 2 ? "" : "cluster ",
                labels[mod.property], mod.weight);
        }
    }
    fprintf(stream, "}\n");
}
