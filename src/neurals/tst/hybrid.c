static void neural_hybrid_check(ecs* world) {
    const neural_group groups[] = {
        { 2, neural_input }, { 2, neural_cluster }, { 1, neural_individual },
        { 1, neural_cluster }, { 1, neural_output },
    };
    const int ends[] = { 0, 0, 2, 3, 5, 7, 9 };
    const neural_connection edges[] = {
        { 0, 2 }, { 1, -1 },  // 2 = 2a - b
        { 2, 0.5f },          // 3 = 0.5 * 2
        { 1, 1 }, { 3, 3 },   // 4 = b + 3 * 3
        { 2, -2 }, { 4, 1 },  // 5 = 4 - 2 * 2
        { 5, 4 }, { 0, 1 },   // output = 4 * 5 + a
    };
    const entity brain = spawn_neural_brain(world, groups, 5, ends, 7, edges, 9);
    zox_tst_check(brain, "hybrid graph failed to spawn");
    if (!brain) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    zox_tst_check(children.length == 6, "expected four individual neurons and two clusters");
    if (children.length != 6) {
        return;
    }
    const entity a = children.value[0], b = children.value[1];
    const entity cluster = children.value[2], other = children.value[4], output = children.value[5];
    zox_tst_check(zox_has(a, InputNeuron) && zox_has(b, InputNeuron) && zox_has(output, OutputNeuron) &&
        zox_has(children.value[3], Neuron), "individual neuron roles");
    zox_tst_check(zox_has(cluster, NeuralCluster) && zox_has(other, NeuralCluster) &&
        zox_getv(cluster, NeuronId) == 2 && zox_getv(other, NeuronId) == 5 &&
        zox_getv(output, NeuronId) == 6, "brain-local neuron IDs");
    zox_tst_check(zox_get(cluster, NeuralConnections)->length == 3 &&
        zox_get(other, NeuralConnections)->length == 2 &&
        zox_get(brain, NeuralConnections)->length == 4, "connections must be owned by their destination");
    zox_setv(a, Signal, 2);
    zox_setv(b, Signal, 1);
    zox_tst_check(neural_evaluate(world, brain), "hybrid graph evaluation failed");
    const float expected[] = { 2, 1, 3, 1.5f, 5.5f, -0.5f, 0 };
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    zox_tst_check(!memcmp(signals->value, expected, sizeof(expected)) && zox_getv(output, Signal) == 0,
        "hybrid signals differ from the hand-calculated result");
    zox_setv(a, Signal, -1);
    zox_setv(b, Signal, 3);
    const lint allocations = zox_allocation_count();
    byte evaluated = 1;
    for (int i = 0; i < 256; i++) {
        evaluated &= neural_evaluate(world, brain);
    }
    const lint allocated = zox_allocation_count() - allocations;
    zox_tst_check(evaluated && zox_getv(output, Signal) == 21, "repeated evaluation used stale signals");
    zox_tst_check(allocated == 0, "steady-state evaluation made %lld allocator calls", (long long) allocated);

    neural_connection invalid[] = { { 1, 1 } };
    const neural_group smaller[] = { { 1, neural_input }, { 1, neural_output } };
    const int two_ends[] = { 0, 1 };
    zox_tst_check(!spawn_neural_brain(world, smaller, 2, two_ends, 2, invalid, 1),
        "self edge accepted");
    invalid[0].source = 2;
    zox_tst_check(!spawn_neural_brain(world, smaller, 2, two_ends, 2, invalid, 1),
        "out-of-range source accepted");

    // The same IDs and edges produce identical results with all ECS neurons.
    const neural_group individuals[] = { { 2, neural_input }, { 4, neural_individual }, { 1, neural_output } };
    const entity flat = spawn_neural_brain(world, individuals, 3, ends, 7, edges, 9);
    const entity sibling = spawn_neural_brain(world, groups, 5, ends, 7, edges, 9);
    zox_tst_check(flat && sibling, "comparison graphs failed to spawn");
    if (!flat || !sibling) {
        return;
    }
    const ordered_children flat_children = zox_get_ordered_children(world, flat);
    const ordered_children sibling_children = zox_get_ordered_children(world, sibling);
    zox_setv(flat_children.value[0], Signal, -1);
    zox_setv(flat_children.value[1], Signal, 3);
    zox_setv(sibling_children.value[0], Signal, -1);
    zox_setv(sibling_children.value[1], Signal, 3);
    const NeuralSignals* hybrid_signals = zox_get(brain, NeuralSignals);
    zox_tst_check(neural_evaluate(world, flat) &&
        !memcmp(zox_get(flat, NeuralSignals)->value, hybrid_signals->value, sizeof(expected)),
        "hybrid and individual layouts produced different signals");
    zox_get(cluster, NeuralConnections)->value[0].weight = 4;
    zox_tst_check(neural_evaluate(world, brain) && zox_getv(output, Signal) == 25 &&
        neural_evaluate(world, sibling) && zox_getv(sibling_children.value[5], Signal) == 21,
        "cluster weight mutation affected another brain or failed to affect its owner");

    // Removing a cluster invalidates the fixed layout rather than using stale slots.
    zox_delete(cluster);
    zox_tst_check(!neural_evaluate(world, brain), "evaluation accepted a missing cluster");
    zox_delete(brain);
    zox_tst_check(!zox_valid(other) && !zox_valid(output), "brain left hybrid children alive");
}
